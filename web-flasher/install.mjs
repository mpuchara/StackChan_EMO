import {ESPLoader, Transport} from "./esptool-bundle.js";
import {activeSlot,assertTable,appIdentity} from "./ota.mjs";
const btn=document.querySelector("#install"), status=document.querySelector("#status"), progress=document.querySelector("progress");
const log=document.querySelector("#log");
function show(s){status.textContent=s}
function line(s){log.textContent=(log.textContent+s+"\n").slice(-18000)}
async function get(name){
    const r=await fetch("./"+name,{cache:"no-store"});
    if(!r.ok) throw Error("Nie udało się pobrać "+name);
    return new Uint8Array(await r.arrayBuffer());
}
async function sha(bytes){return Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",bytes)),x=>x.toString(16).padStart(2,"0")).join("")}
async function verified(name,sums){
    const bytes=await get(name);
    if(!sums[name] || await sha(bytes)!==sums[name]) throw Error("Niezgodna suma SHA-256: "+name);
    return bytes;
}
if(!navigator.serial){btn.disabled=true;show("Użyj Chrome lub Edge na komputerze (Web Serial).")}
btn.addEventListener("click",async()=>{
    btn.disabled=true; progress.value=0; log.textContent="";
    let transport,loader,started=false,finished=false;
    try{
        const port=await navigator.serial.requestPort();
        show("Pobieranie i sprawdzanie firmware…");
        const sumsText=new TextDecoder().decode(await get("SHA256SUMS.txt"));
        const sums=Object.fromEntries(sumsText.trim().split(/\r?\n/).map(x=>{const [h,n]=x.trim().split(/\s+/);return [n,h]}));
        const [bin,table]=await Promise.all([verified("stackchan-voice-app.bin",sums),verified("partition-table-reference.bin",sums)]);
        const target=appIdentity(bin);
        if(target.version!=="1.6.2"||target.project!=="stack-chan"||bin.length>0x4f0000) throw Error("Niezgodny obraz firmware.");
        transport=new Transport(port,true);
        loader=new ESPLoader({transport,baudrate:460800,terminal:{clean:()=>{},writeLine:line,write:line}});
        show("Łączenie z robotem i sprawdzanie konfiguracji…");
        const chip=await loader.main();
        if(!/ESP32-S3/i.test(chip)) throw Error("To nie jest ESP32-S3.");
        assertTable(await loader.readFlash(0x8000,table.length),table);
        const slot=activeSlot(await loader.readFlash(0xd000,0x2000));
        const address=[0x20000,0x510000][slot];
        const installed=appIdentity(await loader.readFlash(address,256));
        if(installed.version!==target.version||installed.project!==target.project) throw Error("Wymagany fabryczny StackChan 1.6.2. Nic nie zapisano.");
        line("Zgodny StackChan 1.6.2; wybrano aktywną partycję automatycznie.");
        if(!confirm("Wykryto zgodny firmware StackChan 1.6.2. Wgrać poprawkę głosu? Ustawienia i druga partycja aplikacji pozostaną nietknięte. Przed aktualizacją zalecana jest kopia flash.")){
            show("Anulowano. Nic nie zapisano.");return;
        }
        show("Wgrywanie poprawki głosu… Nie odłączaj USB.");
        started=true;
        await loader.writeFlash({fileArray:[{data:bin,address}],flashMode:"keep",flashFreq:"keep",flashSize:"keep",eraseAll:false,compress:true,
            reportProgress:(_i,w,t)=>{progress.value=Math.min(100,w/t*100)}});
        show("Weryfikacja zapisu…");
        const digest=await sha(await loader.readFlash(address,bin.length));
        if(digest!==sums["stackchan-voice-app.bin"]) throw Error("Weryfikacja zapisu nie powiodła się.");
        finished=true;progress.value=100;
        await loader.after("hard_reset");
        show("Gotowe. StackChan Classic Voice 1.6.2-voice.1. Sprawdź rozmowę i połączenie z aplikacją.");
    }catch(e){
        show((finished?"Zapis zweryfikowany; zresetuj robota ręcznie. ":started?"Błąd zapisu – nie kasuj flash; w razie potrzeby przywróć kopię. ":"Instalacja zatrzymana przed zapisem. ")+e.message);
        line(String(e));
    }finally{
        if(loader&&!started){try{await loader.after("hard_reset")}catch{}}
        if(transport){try{await transport.disconnect()}catch{}}
        btn.disabled=false;
    }
});
