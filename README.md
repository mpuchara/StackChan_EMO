# StackChan Classic Voice 1.6.2-voice.1

Punkt wyjścia: oficjalny M5Stack StackChan v1.6.2 (28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400). Wszystkie oryginalne pliki firmware przed adapterem odpowiadają upstream bajt w bajt. Nie przenosimy zmian EMO/Classic, w tym limitu głowy, animacji ani ustawień Wi-Fi. Uważaj na skrajne ruchy serwa.

## Głos

Inspiracja: mpuchara/Espen, scripts/prepare.py (utrzymywanie stanu Speaking do końca rzeczywistego playbacku). Adapter firmware/prepare_voice.py nakładany po oficjalnym patchu M5Stack modyfikuje wyłącznie application.cc/.h oraz audio_service.cc/.h Xiaozhi v2.5.2. Zachowuje fabryczne parowanie, OTA, transport, MCP, twarz, język UI i kodek CoreS3. Początkowe pakiety nie giną pomiędzy TTS start a przejściem stanu; 350 ms tolerancji na końcowe pakiety i oczekiwanie na opróżnienie toru PCM; jednorazowy prefill maks. 180 ms, 4 ramki PCM, 3.6 s pakietów Opus, wyższy priorytet dekodera/głośnika. W półdupleksie wyłączony wake-word podczas TTS, dotyk pozostaje. Głos i język odpowiedzi zależą od ustawień agenta Xiaozhi, nie od dekodera. Nie przenosimy sterowników mikrofonu P4 na S3.

## Instalacja (tylko po udanym CI)

https://mpuchara.github.io/StackChan_EMO/classic/

Nie wgrywaj merged-binary ani nie kasuj flash: poprzednia instalacja mogła nadpisać NVS, co jest jedną z hipotez problemu parowania. Nowy instalator zapisuje wyłącznie aplikację. Wymaga zweryfikowanej fabrycznej wersji 1.6.2, zgodności tabeli partycji i assets oraz ustalenia aktywnego slotu z logów bootloadera: OTA_0 0x20000 lub OTA_1 0x510000. Zrób pełną kopię flash, porównaj tabelę z referencją, nie zaznaczaj Erase device. Nie instaluj przy niezgodności lub niepewności. Nie nadpisujemy NVS, otadata, bootloadera, tabeli partycji ani assets. Zachowanie parowania na fizycznym urządzeniu wymaga testu; fabryczne binarium może różnić się od opublikowanego kodu źródłowego.

## Testy akceptacyjne

- Sprawdź połączenie z istniejącą aplikacją bez ponownego parowania, restart i ponowne połączenie.
- 10 odpowiedzi po polsku (krótkie i 30–60 s), brak uciętych sylab, log Voice TTS z dropped=0.
- Dotyk w trakcie mowy, ponowna odpowiedź, utrata Wi-Fi, kamera, tryb MOVE/DANCE (ostrożnie, fabryczny zakres).
- Porównaj identyczny głos Xiaozhi i prompt na Espen i StackChan. Kompilacja nie potwierdza płynności lub zgodności sprzętowej.

Upstream: https://github.com/m5stack/StackChan/tree/28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400
