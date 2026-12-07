// SPDX-License-Identifier: MIT
#pragma once
static constexpr char EMO_PAGE[] = R"EMOHTML(<!doctype html>
<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>StackChan EMO</title><style>
:root{color-scheme:dark;font:16px system-ui;background:#111827;color:#eef2ff}
body{margin:0 auto;padding:24px;max-width:640px}h1{font-size:32px;margin:6px 0}
small{color:#a7b5ca}section{background:#1e293b;border:1px solid #334155;padding:20px;margin:16px 0;border-radius:20px}
label{display:block;margin:14px 0 6px}input,button{box-sizing:border-box;font:inherit;width:100%;padding:12px;border:1px solid #475569;border-radius:10px;background:#111827;color:#fff}
button{background:#9ee6d0;color:#14251e;font-weight:700;margin-top:12px;border:0}input[type=range]{padding:0;accent-color:#9ee6d0} [hidden]{display:none!important}.row{display:flex;justify-content:space-between}
#msg{white-space:pre-wrap;color:#f8cf82}
</style></head><body>
<small>STACKCHAN EMO / LOCAL</small><h1>Twój robot</h1><p>Panel działa bezpośrednio na robocie, bez konta M5Stack.</p>
<section id="login"><h2>Połącz</h2><label for="code">Kod z ekranu LOCAL robota</label>
<input id="code" type="password" maxlength="16" autocomplete="off" autocapitalize="off"><button id="connect">Połącz</button></section>
<section id="setup" hidden><h2>Konfiguracja Wi-Fi</h2><p>Wybierz domową sieć 2,4 GHz. Po zapisaniu robot uruchomi się ponownie. Wróć do domowej sieci i odczytaj nowy adres na ekranie LOCAL.</p>
<label for="ssid">Nazwa sieci (SSID)</label><input id="ssid" maxlength="32" autocomplete="off">
<label for="password">Hasło Wi-Fi</label><input id="password" type="password" maxlength="64" autocomplete="new-password">
<button id="save">Zapisz i uruchom ponownie</button></section>
<section id="panel" hidden><h2>Stan robota</h2><p id="status"></p>
<label class="row" for="volume">Głośność <span id="voltext"></span></label><input type="range" min="0" max="100" id="volume">
<label class="row" for="brightness">Jasność <span id="brtext"></span></label><input type="range" min="5" max="100" id="brightness">
<button id="refresh">Odśwież</button><button id="logout">Rozłącz</button></section>
<p id="msg" role="status"></p><small>Prototyp lokalny. HTTP: używaj tylko zaufanej sieci; nie przekierowuj portu 8080 do internetu.</small>
<script>
const $=id=>document.getElementById(id);let token="",timer=0;
function msg(t){$("msg").textContent=t;}
async function api(path,body){
 const headers={"Authorization":"Bearer "+token};
 if(body!==undefined)headers["Content-Type"]="application/json";
 const r=await fetch("/api/v1/"+path,{method:body===undefined?"GET":"POST",headers,body:body===undefined?undefined:JSON.stringify(body),cache:"no-store"});
 if(!r.ok)throw Error(r.status===401?"Nieprawidłowy lub wygasły kod. Otwórz LOCAL na robocie.":"Błąd "+r.status);
 return r.json();
}
async function status(){
 const s=await api("status");$("login").hidden=true;$("setup").hidden=!s.setup;$("panel").hidden=s.setup;
 $("status").textContent="Bateria: "+s.battery+"% | "+(s.charging?"ładowanie":"zasilanie bateryjne")+" | "+s.ip+" | EMO "+(s.build||"?");
 if(document.activeElement!==$("volume"))$("volume").value=s.volume;
 if(document.activeElement!==$("brightness"))$("brightness").value=Math.max(5,s.brightness);
 $("voltext").textContent=s.volume+"%";$("brtext").textContent=s.brightness+"%";
}
function disconnect(){token="";clearInterval(timer);$("login").hidden=false;$("panel").hidden=true;$("setup").hidden=true;$("code").value="";}
$("connect").onclick=async()=>{token=$("code").value.trim().toLowerCase();try{await status();$("code").value="";msg("");clearInterval(timer);timer=setInterval(()=>status().catch(()=>msg("Brak połączenia. Odśwież lub połącz ponownie.")),3000);}catch(e){disconnect();msg(e.message);}};
$("save").onclick=async()=>{try{await api("wifi",{ssid:$("ssid").value,password:$("password").value});$("password").value="";clearInterval(timer);msg("Zapisano. Robot uruchamia się ponownie.");$("save").disabled=true;}catch(e){msg(e.message);}};
for(const name of ["volume","brightness"]){$(name).oninput=()=>$(name==="volume"?"voltext":"brtext").textContent=$(name).value+"%";$(name).onchange=async()=>{try{await api("settings",{[name]:Number($(name).value)});msg("Zapisano.");}catch(e){msg(e.message);}};}
$("refresh").onclick=()=>status().catch(e=>msg(e.message));$("logout").onclick=()=>{disconnect();msg("Rozłączono.");};
</script></body></html>)EMOHTML";
