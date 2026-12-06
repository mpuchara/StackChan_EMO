# StackChan Classic Voice 1.6.2-voice.1

> **BLOCKER — StackChan World pairing (2026-12-06): do not install this build if you need the official mobile app.** The public upstream v1.6.2 includes only placeholder implementations of `secret_logic::generate_auth_token()` and `generate_handshake_token()`; the official production authentication implementation is not published. M5Stack confirmed this in [upstream issue #134](https://github.com/m5stack/StackChan/issues/134). Preserving NVS or removing the audio patch does not supply the missing production component. Restore the official M5Burner firmware for official app compatibility. The audio adapter is retained for development only; no supported production authentication fix is available. The exact error on the user's device still requires a log.

Punkt wyjścia: oficjalny M5Stack StackChan v1.6.2 (28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400). Wszystkie oryginalne pliki firmware przed adapterem odpowiadają upstream bajt w bajt. Nie przenosimy zmian EMO/Classic, w tym limitu głowy, animacji ani ustawień Wi-Fi. Uważaj na skrajne ruchy serwa.

## Głos

Inspiracja: mpuchara/Espen, scripts/prepare.py (utrzymywanie stanu Speaking do końca rzeczywistego playbacku). Adapter firmware/prepare_voice.py nakładany po oficjalnym patchu M5Stack modyfikuje wyłącznie application.cc/.h oraz audio_service.cc/.h Xiaozhi v2.5.2. Nie zmienia publicznego kodu parowania, OTA, transportu, MCP, twarzy, języka UI ani kodeka CoreS3. Publiczny kod parowania nie zawiera jednak produkcyjnej autoryzacji M5Stack. Początkowe pakiety nie giną pomiędzy TTS start a przejściem stanu; 350 ms tolerancji na końcowe pakiety i oczekiwanie na opróżnienie toru PCM; jednorazowy prefill maks. 180 ms, 4 ramki PCM, 3.6 s pakietów Opus, wyższy priorytet dekodera/głośnika. W półdupleksie wyłączony wake-word podczas TTS, dotyk pozostaje. Głos i język odpowiedzi zależą od ustawień agenta Xiaozhi, nie od dekodera. Nie przenosimy sterowników mikrofonu P4 na S3.

## Instalacja (tylko po udanym CI)

https://mpuchara.github.io/StackChan_EMO/classic/

Instalator ma jeden przycisk. Automatycznie odczytuje tabelę partycji, otadata i identyfikator aplikacji oraz sprawdza sumę SHA-256. Wybiera aktywny slot bez ingerencji w NVS, otadata, bootloader, drugą partycję aplikacji i assets. Wymaga fabrycznej wersji 1.6.2 z identycznym układem partycji i zgodnymi assets. Zrób kopię flash przed aktualizacją. Nie używa pełnego kasowania. Przy niezgodności zatrzymuje się przed zapisem. Fabryczne binarium może różnić się od opublikowanego kodu źródłowego; zachowanie parowania nadal wymaga testu sprzętowego.

## Testy akceptacyjne

- Sprawdź połączenie z istniejącą aplikacją bez ponownego parowania, restart i ponowne połączenie.
- 10 odpowiedzi po polsku (krótkie i 30–60 s), brak uciętych sylab, log Voice TTS z dropped=0.
- Dotyk w trakcie mowy, ponowna odpowiedź, utrata Wi-Fi, kamera, tryb MOVE/DANCE (ostrożnie, fabryczny zakres).
- Porównaj identyczny głos Xiaozhi i prompt na Espen i StackChan. Kompilacja nie potwierdza płynności lub zgodności sprzętowej.

Upstream: https://github.com/m5stack/StackChan/tree/28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400
