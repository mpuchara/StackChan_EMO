// SPDX-License-Identifier: MIT
#pragma once
static constexpr char EMO_PAGE[] = R"EMOHTML(<!doctype html>
<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>StackChan EMO</title><style>
:root{color-scheme:dark;font:16px system-ui;background:#111827;color:#eef2ff}
body{margin:0 auto;padding:24px;max-width:640px}h1{font-size:32px;margin:6px 0}
small{color:#a7b5ca}section{background:#1e293b;border:1px solid #334155;padding:20px;margin:16px 0;border-radius:20px}
label{display:block;margin:14px 0 6px}input,button,select{box-sizing:border-box;font:inherit;width:100%;padding:12px;border:1px solid #475569;border-radius:10px;background:#111827;color:#fff}
input[type=checkbox]{width:auto;margin-right:8px}button{background:#9ee6d0;color:#14251e;font-weight:700;margin-top:12px;border:0}input[type=range]{padding:0;accent-color:#9ee6d0} [hidden]{display:none!important}.row{display:flex;justify-content:space-between}
#msg{white-space:pre-wrap;color:#f8cf82}
</style></head><body>
<small>STACKCHAN EMO / LOCAL</small><h1>Twój robot</h1><p>Panel działa bezpośrednio na robocie, bez konta M5Stack.</p>
<section id="setup" hidden><h2>Konfiguracja Wi-Fi</h2><p>Wybierz domową sieć 2,4 GHz. Po zapisaniu robot uruchomi się ponownie. Wróć do domowej sieci i odczytaj nowy adres na ekranie LOCAL.</p>
<label for="ssid">Nazwa sieci (SSID)</label><input id="ssid" maxlength="32" autocomplete="off">
<label for="password">Hasło Wi-Fi</label><input id="password" type="password" maxlength="64" autocomplete="new-password">
<button id="save">Zapisz i uruchom ponownie</button></section>
<section id="panel" hidden><h2>Stan robota</h2><p id="status"></p>
<label class="row" for="volume">Głośność <span id="voltext"></span></label><input type="range" min="0" max="100" id="volume">
<label class="row" for="brightness">Jasność <span id="brtext"></span></label><input type="range" min="5" max="100" id="brightness">
<button id="refresh">Odśwież</button></section>
<div id="controls" hidden>
<section><h2>AVATAR</h2><p id="avatarState">Otwórz AVATAR z głównego menu robota lub przyciskiem poniżej.</p>
<button id="openAvatar">Otwórz AVATAR</button>
<label>Emocja</label><select id="emotion"><option value="neutral">Neutralna</option><option value="happy">Radość</option><option value="sad">Smutek</option><option value="angry">Złość</option><option value="doubt">Zdziwienie</option><option value="sleepy">Senność</option></select><button id="applyEmotion">Zmień emocję</button></section>
<section><h2>MOVE</h2><label>Obrót głowy: <span id="yawval">0</span>°</label><input id="yaw" type="range" min="-90" max="90" value="0">
<label>Pochylenie: <span id="pitchval">45</span>°</label><input id="pitch" type="range" min="5" max="55" value="45">
<button id="move">Przesuń głowę</button><button id="home">Pozycja neutralna</button><button id="stopMove">STOP</button></section>
<section><h2>DANCE</h2><p>Krótki, 15-sekundowy układ ruchów i emocji, bez muzyki.</p><button id="dance">Tańcz</button><button id="stopDance">Zatrzymaj</button></section>
<section><h2>AI.AGENT / Xiaozhi</h2><p>Zapisz konfigurację przed uruchomieniem AI.AGENT na ekranie robota. Aktywacja Xiaozhi wymaga kodu z ekranu i konta na wybranym serwerze.</p>
<label>Adres serwera konfiguracji Xiaozhi (HTTPS)</label><input id="ota" placeholder="https://api.tenclass.net/xiaozhi/ota/" maxlength="200" autocomplete="off">
<label>Automatyczne wyłączenie po bezczynności (sekundy, 0 = wyłączone)</label><input type="number" id="idle" min="0" max="3600" step="1">
<label>Ruchy w spoczynku</label><select id="movement"><option value="0">Wyłączone</option><option value="1">Małe</option><option value="2">Średnie</option><option value="3">Duże</option></select>
<label><input type="checkbox" id="chargingShutdown"> Pozwól wyłączać podczas ładowania</label>
<label><input type="checkbox" id="autostart"> Start AI.AGENT przy włączeniu robota</label>
<button id="saveAI">Zapisz ustawienia Xiaozhi</button></section></div>
<p id="msg" role="status"></p><small>Panel bez hasła. Każdy w tej samej sieci może sterować robotem. Otwarty hotspot nie szyfruje danych Wi-Fi. Używaj tylko w zaufanym otoczeniu; nie wystawiaj portu 8080 do internetu.</small>
<script>
const $=id=>document.getElementById(id);let timer=0,aiLoaded=false;
function msg(t){$("msg").textContent=t;}
async function api(path,body){
 const headers={};
 if(body!==undefined)headers["Content-Type"]="application/json";
 const r=await fetch("/api/v1/"+path,{method:body===undefined?"GET":"POST",headers,body:body===undefined?undefined:JSON.stringify(body),cache:"no-store"});
 if(!r.ok)throw Error(r.status===409?"Otwórz AVATAR w menu robota i spróbuj ponownie.":"Błąd "+r.status);
 return r.json();
}
async function status(){
 const s=await api("status");$("setup").hidden=!s.setup;$("panel").hidden=s.setup;$("controls").hidden=s.setup;
 $("status").textContent="Bateria: "+s.battery+"% | "+(s.charging?"ładowanie":"zasilanie bateryjne")+" | "+s.ip+" | EMO "+(s.build||"?");
 if(document.activeElement!==$("volume"))$("volume").value=s.volume;
 if(document.activeElement!==$("brightness"))$("brightness").value=Math.max(5,s.brightness);
 $("voltext").textContent=s.volume+"%";$("brtext").textContent=s.brightness+"%";
 $("avatarState").textContent=s.avatar?"AVATAR aktywny":"Otwórz AVATAR z głównego menu robota.";
 for(const id of ["applyEmotion","move","home","dance","stopMove","stopDance"])$(id).disabled=!s.avatar;
 if(!aiLoaded&&!s.setup){$("idle").value=s.idle;$("movement").value=s.movement;$("chargingShutdown").checked=s.chargingShutdown;$("autostart").checked=s.autostart;$("ota").value=s.ota||"";aiLoaded=true;}
}
$("save").onclick=async()=>{try{await api("wifi",{ssid:$("ssid").value,password:$("password").value});$("password").value="";clearInterval(timer);msg("Zapisano. Robot uruchamia się ponownie.");$("save").disabled=true;}catch(e){msg(e.message);}};
for(const name of ["volume","brightness"]){$(name).oninput=()=>$(name==="volume"?"voltext":"brtext").textContent=$(name).value+"%";$(name).onchange=async()=>{try{await api("settings",{[name]:Number($(name).value)});msg("Zapisano.");}catch(e){msg(e.message);}};}
$("refresh").onclick=()=>{aiLoaded=false;status().catch(e=>msg(e.message));};
async function command(action,extra={}){try{await api("control",{action,...extra});msg("Polecenie wysłane.");await status();}catch(e){msg(e.message);}}
$("openAvatar").onclick=()=>command("avatar");
$("applyEmotion").onclick=()=>command("emotion",{emotion:$("emotion").value});
for(const id of ["yaw","pitch"])$(id).oninput=()=>$(id+"val").textContent=$(id).value;
$("move").onclick=()=>command("move",{yaw:Number($("yaw").value),pitch:Number($("pitch").value)});
$("home").onclick=()=>command("home");$("stopMove").onclick=$("stopDance").onclick=()=>command("stop");$("dance").onclick=()=>command("dance");
$("saveAI").onclick=async()=>{try{await api("xiaozhi",{idle:Number($("idle").value),movement:Number($("movement").value),chargingShutdown:$("chargingShutdown").checked,autostart:$("autostart").checked,ota:$("ota").value.trim()});msg("Ustawienia zapisane. Uruchom AI.AGENT na robocie.");}catch(e){msg(e.message);}};
status().catch(e=>msg(e.message));timer=setInterval(()=>status().catch(()=>msg("Brak połączenia z robotem.")),3000);
</script></body></html>)EMOHTML";
