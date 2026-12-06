// SPDX-License-Identifier: MIT
// Only MUSIC and GEMINI use this fixed media bar. Stock app UI is unchanged.
#include "emo_media_bar.h"
#include <lvgl.h>
#include <hal/hal.h>
#include <algorithm>
#include <cstdio>
#include <utility>
namespace {
lv_obj_t* root=nullptr;
lv_obj_t* info=nullptr;
lv_obj_t* vol=nullptr;
uint32_t last_update=0;
std::function<void()> home_action;
void click(lv_event_t* e) {
    int delta=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    if(delta==0) { if(home_action) home_action(); return; }
    int level=std::clamp(int(GetHAL().getSpeakerVolume())+delta,0,100);
    GetHAL().setSpeakerVolume(static_cast<uint8_t>(level),true);
    last_update=0;
}
lv_obj_t* text(lv_obj_t* parent,const char* s,int x,int y,uint32_t color) {
    auto* label=lv_label_create(parent);
    lv_label_set_text(label,s);
    lv_obj_set_style_text_color(label,lv_color_hex(color),0);
    lv_obj_set_style_text_font(label,&lv_font_montserrat_14,0);
    lv_obj_set_pos(label,x,y);
    return label;
}
void button(int x,int width,const char* s,int delta,uint32_t primary) {
    auto* b=lv_button_create(root);
    lv_obj_set_pos(b,x,3);
    lv_obj_set_size(b,width,32);
    lv_obj_set_style_radius(b,8,0);
    lv_obj_set_style_bg_color(b,lv_color_hex(primary),0);
    auto* label=lv_label_create(b);
    lv_label_set_text(label,s);
    lv_obj_center(label);
    lv_obj_add_event_cb(b,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(delta)));
}
}
namespace emo_media_bar {
void create(uint32_t secondary,uint32_t primary,std::function<void()> home) {
    destroy();
    home_action=std::move(home);
    root=lv_obj_create(lv_layer_top());
    lv_obj_set_size(root,320,height);
    lv_obj_align(root,LV_ALIGN_TOP_MID,0,0);
    lv_obj_set_style_pad_all(root,0,0);
    lv_obj_set_style_radius(root,0,0);
    lv_obj_set_style_border_width(root,0,0);
    lv_obj_set_style_bg_color(root,lv_color_hex(secondary),0);
    lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    button(4,42,LV_SYMBOL_HOME,0,primary);
    info=text(root,"",54,11,primary);
    button(193,40,LV_SYMBOL_MINUS,-10,primary);
    vol=text(root,"",238,11,primary);
    button(275,41,LV_SYMBOL_PLUS,10,primary);
    last_update=0;
    update();
}
void update() {
    if(!root) return;
    uint32_t now=GetHAL().millis();
    if(last_update && now-last_update<400) return;
    last_update=now;
    char buffer[48];
    std::snprintf(buffer,sizeof(buffer),"%s  %u%%",LV_SYMBOL_BATTERY_FULL,
        unsigned(GetHAL().getBatteryLevel()));
    lv_label_set_text(info,buffer);
    std::snprintf(buffer,sizeof(buffer),"%u",unsigned(GetHAL().getSpeakerVolume()));
    lv_label_set_text(vol,buffer);
}
void destroy() {
    if(root) lv_obj_delete(root);
    root=nullptr; info=nullptr; vol=nullptr; home_action={};
}
}
