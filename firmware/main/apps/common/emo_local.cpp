// SPDX-License-Identifier: MIT
#include "emo_local.h"
#include "emo_local_page.h"
#include <hal/hal.h>
#include <wifi_manager.h>
#include <ssid_manager.h>
#include <esp_wifi.h>
#include <esp_wifi_default.h>
#include <esp_netif.h>
#include <esp_http_server.h>
#include <stackchan/stackchan.h>
#include <settings.h>
#include <esp_log.h>
#include <cJSON.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
namespace {
constexpr char TAG[]="EMO-LOCAL";
constexpr int PORT=8080;
httpd_handle_t server=nullptr;
esp_netif_t* ap_netif=nullptr;
bool owns_ap=false;
std::atomic<bool> in_setup{false};
bool waiting_sta=false;
uint32_t started=0,last_snapshot=0;
std::mutex guard;
std::string ip,ssid;
std::atomic<bool> avatar_active{false};
std::atomic<bool> launch_avatar{false};
bool dancing=false; uint32_t dance_start=0,dance_tick=0; int dance_step=0;
struct Snapshot { int battery=0,volume=0,brightness=0; bool charging=false; XiaozhiConfig_t ai{}; std::string ota; } snap;
struct Pending { int volume=-1,brightness=-1; bool wifi=false; std::string ssid,password,action,emotion,ota; int yaw=0,pitch=45,idle=-1,movement=-1,charging=-1,autostart=-1; bool ai=false; } pending;
uint32_t reboot_at=0;
esp_err_t reply(httpd_req_t* r,const char* status,const char* body) {
    httpd_resp_set_status(r,status);
    httpd_resp_set_type(r,"application/json");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    return httpd_resp_sendstr(r,body);
}
bool valid_host(httpd_req_t* r) {
    char host[64]{};
    if(httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK)return false;
    std::lock_guard<std::mutex> lock(guard);
    return !ip.empty() && std::string(host)==ip+":"+std::to_string(PORT);
}
bool authorized(httpd_req_t* r) {
    // No password by request. Require numeric Host and reject cross-origin
    // browser writes (DNS rebinding and CSRF mitigation, not authentication).
    if(!valid_host(r))return false;
    char origin[96]{};
    if(httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof(origin))==ESP_OK){
        std::lock_guard<std::mutex> lock(guard);
        return std::string(origin)=="http://"+ip+":"+std::to_string(PORT);
    }
    return httpd_req_get_hdr_value_len(r,"Origin")==0;
}
esp_err_t home(httpd_req_t* r) {
    if(!valid_host(r))return reply(r,"403 Forbidden","{}");
    httpd_resp_set_type(r,"text/html; charset=utf-8");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'");
    return httpd_resp_send(r,EMO_PAGE,HTTPD_RESP_USE_STRLEN);
}
esp_err_t status(httpd_req_t* r) {
    if(!authorized(r))return reply(r,"401 Unauthorized","{}");
    cJSON* j=cJSON_CreateObject();if(!j)return reply(r,"500 Internal Server Error","{}");
    {
        std::lock_guard<std::mutex> lock(guard);
        cJSON_AddStringToObject(j,"build",EMO_BUILD_ID);
        cJSON_AddBoolToObject(j,"setup",in_setup.load());
        cJSON_AddStringToObject(j,"ip",ip.c_str());
        cJSON_AddNumberToObject(j,"battery",snap.battery);
        cJSON_AddBoolToObject(j,"charging",snap.charging);
        cJSON_AddNumberToObject(j,"volume",snap.volume);
        cJSON_AddNumberToObject(j,"brightness",snap.brightness);
        cJSON_AddBoolToObject(j,"avatar",avatar_active.load());
        cJSON_AddNumberToObject(j,"idle",snap.ai.idleShutdownTimeSeconds);
        cJSON_AddNumberToObject(j,"movement",snap.ai.idleRandomMovementLevel);
        cJSON_AddBoolToObject(j,"chargingShutdown",snap.ai.allowShutdownWhenCharging);
        cJSON_AddBoolToObject(j,"autostart",snap.ai.startAiAgentOnBoot);
        cJSON_AddStringToObject(j,"ota",snap.ota.c_str());
    }
    char* out=cJSON_PrintUnformatted(j);cJSON_Delete(j);
    if(!out)return reply(r,"500 Internal Server Error","{}");
    auto result=reply(r,"200 OK",out);cJSON_free(out);return result;
}
cJSON* body_json(httpd_req_t* r) {
    char ct[64]{};
    if(httpd_req_get_hdr_value_str(r,"Content-Type",ct,sizeof(ct))!=ESP_OK || std::string(ct)!="application/json")return nullptr;
    if(r->content_len==0||r->content_len>512)return nullptr;
    char b[513];size_t pos=0;
    while(pos<r->content_len){int n=httpd_req_recv(r,b+pos,r->content_len-pos);if(n<=0)return nullptr;pos+=n;}
    b[pos]=0;return cJSON_ParseWithLengthOpts(b,pos+1,nullptr,true);
}
esp_err_t settings(httpd_req_t* r) {
    if(!authorized(r))return reply(r,"401 Unauthorized","{}");
    if(in_setup.load())return reply(r,"409 Conflict","{}");
    cJSON* j=body_json(r);if(!j)return reply(r,"400 Bad Request","{}");
    auto* v=cJSON_GetObjectItemCaseSensitive(j,"volume");
    auto* b=cJSON_GetObjectItemCaseSensitive(j,"brightness");
    bool valid=cJSON_IsObject(j)&&(v||b)&&(!v||(cJSON_IsNumber(v)&&v->valuedouble==v->valueint&&v->valueint>=0&&v->valueint<=100))&&(!b||(cJSON_IsNumber(b)&&b->valuedouble==b->valueint&&b->valueint>=5&&b->valueint<=100));
    if(valid){std::lock_guard<std::mutex> lock(guard);if(v)pending.volume=v->valueint;if(b)pending.brightness=b->valueint;}
    cJSON_Delete(j);return valid?reply(r,"200 OK","{\"ok\":true}"):reply(r,"400 Bad Request","{}");
}
esp_err_t wifi_setup(httpd_req_t* r) {
    if(!authorized(r))return reply(r,"401 Unauthorized","{}");
    if(!in_setup.load())return reply(r,"409 Conflict","{}");
    cJSON* j=body_json(r);if(!j)return reply(r,"400 Bad Request","{}");
    auto* s=cJSON_GetObjectItemCaseSensitive(j,"ssid");auto* p=cJSON_GetObjectItemCaseSensitive(j,"password");
    bool valid=cJSON_IsString(s)&&cJSON_IsString(p)&&strlen(s->valuestring)>=1&&strlen(s->valuestring)<=32&&strlen(p->valuestring)<=64&&(strlen(p->valuestring)==0||strlen(p->valuestring)>=8);
    bool busy=false;
    if(valid){std::lock_guard<std::mutex> lock(guard);busy=pending.wifi;if(!busy){pending.ssid=s->valuestring;pending.password=p->valuestring;pending.wifi=true;}}
    cJSON_Delete(j);
    if(busy)return reply(r,"409 Conflict","{}");
    return valid?reply(r,"200 OK","{\"ok\":true}"):reply(r,"400 Bad Request","{}");
}
bool integer(cJSON* x,int lo,int hi){return cJSON_IsNumber(x)&&x->valuedouble==x->valueint&&x->valueint>=lo&&x->valueint<=hi;}
esp_err_t control(httpd_req_t* r){
    if(!authorized(r))return reply(r,"403 Forbidden","{}");
    if(in_setup.load())return reply(r,"409 Conflict","{}");
    cJSON* j=body_json(r);if(!j)return reply(r,"400 Bad Request","{}");
    auto* a=cJSON_GetObjectItemCaseSensitive(j,"action");
    std::string action=cJSON_IsString(a)?a->valuestring:"";
    auto* y=cJSON_GetObjectItemCaseSensitive(j,"yaw");auto* p=cJSON_GetObjectItemCaseSensitive(j,"pitch");
    auto* e=cJSON_GetObjectItemCaseSensitive(j,"emotion");
    std::string emotion=cJSON_IsString(e)?e->valuestring:"";
    bool valid=action=="avatar"||action=="dance"||action=="stop"||action=="home"||
        (action=="move"&&integer(y,-90,90)&&integer(p,5,55))||
        (action=="emotion"&&(emotion=="neutral"||emotion=="happy"||emotion=="angry"||emotion=="sad"||emotion=="doubt"||emotion=="sleepy"));
    if(valid && action!="avatar" && action!="stop" && !avatar_active.load()){cJSON_Delete(j);return reply(r,"409 Conflict","{}");}
    if(valid){
        std::lock_guard<std::mutex> lock(guard);
        pending.action=action;pending.emotion=emotion;
        if(action=="move"){pending.yaw=y->valueint;pending.pitch=p->valueint;}
    }
    cJSON_Delete(j);return valid?reply(r,"200 OK","{\"ok\":true}"):reply(r,"400 Bad Request","{}");
}
esp_err_t ai_settings(httpd_req_t* r){
    if(!authorized(r))return reply(r,"403 Forbidden","{}");
    if(in_setup.load())return reply(r,"409 Conflict","{}");
    cJSON* j=body_json(r);if(!j)return reply(r,"400 Bad Request","{}");
    auto* idle=cJSON_GetObjectItemCaseSensitive(j,"idle");
    auto* movement=cJSON_GetObjectItemCaseSensitive(j,"movement");
    auto* charging=cJSON_GetObjectItemCaseSensitive(j,"chargingShutdown");
    auto* autostart=cJSON_GetObjectItemCaseSensitive(j,"autostart");
    auto* ota=cJSON_GetObjectItemCaseSensitive(j,"ota");
    std::string url=cJSON_IsString(ota)?ota->valuestring:"";
    bool valid=integer(idle,0,3600)&&integer(movement,0,3)&&cJSON_IsBool(charging)&&cJSON_IsBool(autostart)&&cJSON_IsString(ota)&&url.size()<=200&&(url.empty()||url.rfind("https://",0)==0)&&url.find_first_of("\r\n\t @?#")==std::string::npos;
    if(valid){std::lock_guard<std::mutex> lock(guard);pending.ai=true;pending.idle=idle->valueint;pending.movement=movement->valueint;pending.charging=cJSON_IsTrue(charging);pending.autostart=cJSON_IsTrue(autostart);pending.ota=url;}
    cJSON_Delete(j);return valid?reply(r,"200 OK","{\"ok\":true}"):reply(r,"400 Bad Request","{}");
}
void stop_http(){if(server){httpd_stop(server);server=nullptr;}}
bool start_http() {
    if(server)return true;
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();cfg.server_port=PORT;cfg.ctrl_port=32772;cfg.stack_size=6144;cfg.max_uri_handlers=8;cfg.max_open_sockets=3;cfg.lru_purge_enable=true;cfg.recv_wait_timeout=5;cfg.send_wait_timeout=5;
    if(httpd_start(&server,&cfg)!=ESP_OK){server=nullptr;return false;}
    auto add=[](const char* path,httpd_method_t method,esp_err_t(*fn)(httpd_req_t*)){
        httpd_uri_t u{};u.uri=path;u.method=method;u.handler=fn;return httpd_register_uri_handler(server,&u)==ESP_OK;
    };
    if(!add("/",HTTP_GET,home)||!add("/api/v1/status",HTTP_GET,status)||!add("/api/v1/settings",HTTP_POST,settings)||!add("/api/v1/wifi",HTTP_POST,wifi_setup)||!add("/api/v1/control",HTTP_POST,control)||!add("/api/v1/xiaozhi",HTTP_POST,ai_settings)){stop_http();return false;}
    return true;
}
void clear_ap(){
    if(!ap_netif)return;
    esp_wifi_stop();
    if(owns_ap)esp_netif_destroy_default_wifi(ap_netif);
    ap_netif=nullptr;owns_ap=false;
}
bool begin_ap(){
    stop_http();waiting_sta=false;
    auto& w=WifiManager::GetInstance();w.StopStation();if(w.IsConfigMode())w.StopConfigAp();
    esp_wifi_stop();
    const auto mac=GetHAL().getFactoryMac();
    char name[32];std::snprintf(name,sizeof(name),"StackChan-EMO-%02X%02X",mac[4],mac[5]);
    ap_netif=esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if(!ap_netif){ap_netif=esp_netif_create_default_wifi_ap();owns_ap=true;}
    if(!ap_netif)return false;
    wifi_config_t cfg{};std::memcpy(cfg.ap.ssid,name,strlen(name));cfg.ap.ssid_len=strlen(name);
    cfg.ap.channel=1;cfg.ap.max_connection=2;cfg.ap.authmode=WIFI_AUTH_OPEN;
    if(esp_wifi_set_mode(WIFI_MODE_AP)!=ESP_OK||esp_wifi_set_config(WIFI_IF_AP,&cfg)!=ESP_OK||esp_wifi_start()!=ESP_OK){clear_ap();return false;}
    {std::lock_guard<std::mutex> lock(guard);ssid=name;ip="192.168.4.1";}
    in_setup=true;
    ESP_LOGI(TAG,"Local setup AP active (open)");
    return start_http();
}
}
namespace emo_local {
void start(bool force_setup){
    auto& w=WifiManager::GetInstance();
    if(!w.IsInitialized()){WifiManagerConfig cfg;cfg.ssid_prefix="StackChan-EMO";cfg.language="en-US";if(!w.Initialize(cfg)){ESP_LOGE(TAG,"WiFi initialization failed");return;}}
    if(force_setup||SsidManager::GetInstance().GetSsidList().empty()){
        if(!begin_ap())ESP_LOGE(TAG,"Local setup start failed");
        return;
    }
    waiting_sta=true;started=GetHAL().millis();w.StartStation();
}
void update(){
    auto& w=WifiManager::GetInstance();
    if(waiting_sta&&w.IsConnected()){waiting_sta=false;GetHAL().startSntp();}
    if(waiting_sta&&GetHAL().millis()-started>=35000){if(!begin_ap())ESP_LOGE(TAG,"Fallback AP failed");}
    if(!in_setup.load()&&w.IsConnected()){
        const auto address=w.GetIpAddress();
        if(!address.empty()){{std::lock_guard<std::mutex> lock(guard);ip=address;}if(!server)start_http();}
    }
    if(!in_setup.load()&&!w.IsConnected()&&server){stop_http();std::lock_guard<std::mutex> lock(guard);ip.clear();}
    Pending work;
    {std::lock_guard<std::mutex> lock(guard);work=std::move(pending);pending=Pending{};}
    if(!in_setup.load()){
        if(work.volume>=0)GetHAL().setSpeakerVolume(static_cast<uint8_t>(work.volume),true);
        if(work.brightness>=0)GetHAL().setBackLightBrightness(static_cast<uint8_t>(work.brightness),true);
        if(work.ai){
            auto cfg=GetHAL().getXiaozhiConfig();
            cfg.idleShutdownTimeSeconds=work.idle;cfg.idleRandomMovementLevel=work.movement;
            cfg.allowShutdownWhenCharging=work.charging;cfg.startAiAgentOnBoot=work.autostart;
            GetHAL().setXiaozhiConfig(cfg);
            Settings settings("wifi",true);settings.SetString("ota_url",work.ota);
        }
        if(!work.action.empty()){
            if(!avatar_active.load() && work.action=="avatar"){
                // Only launcher may open AVATAR; commands issued in another app
                // are not allowed to interrupt that app or drive its servos.
                launch_avatar=true;
            }else if(avatar_active.load()){
                LvglLockGuard lock;
                auto& sc=GetStackChan();
                if(work.action=="dance"){dancing=true;dance_start=GetHAL().millis();dance_tick=0;dance_step=0;}
                else if(work.action=="stop"||work.action=="home"||work.action=="move"||work.action=="avatar"){
                    dancing=false;sc.motion().stop();
                    if(work.action=="home")sc.motion().moveWithSpeed(0,450,350);
                    if(work.action=="move")sc.motion().moveWithSpeed(work.yaw*10,work.pitch*10,350);
                }else if(work.action=="emotion"&&sc.hasAvatar()){
                    using E=stackchan::avatar::Emotion;
                    E e=E::Neutral;
                    if(work.emotion=="happy")e=E::Happy;else if(work.emotion=="sad")e=E::Sad;else if(work.emotion=="angry")e=E::Angry;else if(work.emotion=="doubt")e=E::Doubt;else if(work.emotion=="sleepy")e=E::Sleepy;
                    sc.avatar().setEmotion(e);
                }
            }
        }
        if(dancing&&avatar_active.load()){
            const auto now=GetHAL().millis();
            if(now-dance_start>=15000){dancing=false;LvglLockGuard lock;GetStackChan().motion().stop();}
            else if(now-dance_tick>=650){
                dance_tick=now; LvglLockGuard lock;
                auto& sc=GetStackChan();int side=(dance_step++%2)?1:-1;
                sc.motion().moveWithSpeed(side*180,side>0?500:380,350);
                if(sc.hasAvatar())sc.avatar().setEmotion(stackchan::avatar::Emotion::Happy);
            }
        }
    }
    if(work.wifi&&in_setup.load()&&!reboot_at){
        SsidManager::GetInstance().AddSsid(work.ssid,work.password);
        reboot_at=GetHAL().millis()+1500;
    }
    if(reboot_at&&static_cast<int32_t>(GetHAL().millis()-reboot_at)>=0){stop();GetHAL().reboot();}
    if(GetHAL().millis()-last_snapshot>=500){
        last_snapshot=GetHAL().millis();
        Snapshot next{GetHAL().getBatteryLevel(),GetHAL().getSpeakerVolume(),GetHAL().getBackLightBrightness(),GetHAL().isBatteryCharging()};
        next.ai=GetHAL().getXiaozhiConfig();
        {Settings settings("wifi",false);next.ota=settings.GetString("ota_url","");}
        std::lock_guard<std::mutex> lock(guard);snap=next;
    }
}
void stop(){stop_http();clear_ap();if(WifiManager::GetInstance().IsInitialized())WifiManager::GetInstance().StopStation();in_setup=false;waiting_sta=false;std::lock_guard<std::mutex> lock(guard);ip.clear();pending=Pending{};}
bool setup_mode(){return in_setup.load();}
bool take_avatar_request(){return launch_avatar.exchange(false);}
void set_avatar_active(bool active){avatar_active=active;if(!active){dancing=false;launch_avatar=false;}}
std::string screen_text(){
    std::lock_guard<std::mutex> lock(guard);
    if(in_setup.load())return "Wi-Fi setup (open)\n"+ssid+"\nhttp://192.168.4.1:8080\nNo password";
    if(ip.empty())return "Connecting to Wi-Fi...\nIf needed: SETUP > Change Wi-Fi";
    return "Local web & app\nhttp://"+ip+":8080\nNo password\nSame Wi-Fi network required";
}
}
