// ESP-IDF OTA selection (same sequence CRC as otatool.py).
export function otaCrc(seq) {
    let c = 0;
    for (let i=0;i<4;i++) {
        c ^= (seq >>> (8*i)) & 255;
        for (let j=0;j<8;j++) c = (c >>> 1) ^ ((c & 1) ? 0xedb88320 : 0);
    }
    return (c ^ 0xffffffff) >>> 0;
}
export function activeSlot(raw) {
    if (raw.length !== 0x2000) throw Error("Niepełny odczyt OTA.");
    if (raw.every(v => v === 255)) return 0;
    const d = new DataView(raw.buffer, raw.byteOffset, raw.byteLength);
    const valid = [];
    for (const p of [0,0x1000]) {
        const seq=d.getUint32(p,true), state=d.getUint32(p+24,true), crc=d.getUint32(p+28,true);
        if (!seq || seq===0xffffffff || crc!==otaCrc(seq) || state===3 || state===4) continue;
        valid.push({seq,state});
    }
    if (!valid.length) throw Error("Nie można bezpiecznie ustalić aktywnej partycji.");
    valid.sort((a,b)=>b.seq-a.seq);
    if (valid[0].state!==2 && valid[0].state!==0xffffffff)
        throw Error("Aktualizacja OTA nie została jeszcze zatwierdzona. Uruchom robota i spróbuj ponownie.");
    return (valid[0].seq-1)%2;
}
export function assertTable(actual,expected) {
    if (expected.length !== 0xc00 && expected.length !== 0x1000) throw Error("Nieprawidłowa referencyjna tabela partycji.");
    if (actual.length !== expected.length || actual.some((b,i)=>b!==expected[i])) throw Error("Inna tabela partycji niż w oficjalnym firmware 1.6.2. Nic nie zapisano.");
}
export function appIdentity(bytes) {
    if (bytes.length<256 || bytes[0]!==0xe9 || new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength).getUint32(32,true)!==0xabcd5432)
        throw Error("Nie można rozpoznać aplikacji ESP-IDF.");
    const read=(offset)=>new TextDecoder().decode(bytes.subarray(offset,offset+32)).split("\0")[0];
    return {version:read(48),project:read(80)};
}
