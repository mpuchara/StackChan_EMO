# StackChan EMO – clean baseline

Upstream: https://github.com/m5stack/StackChan  
Pinned source: 28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400 (firmware v1.6.2)

The project started from the official public source at this commit. See the media additions below for subsequent changes.
The upstream WeCom workflow is kept under .github/upstream-workflows, inactive.

Our additions are this file, web-flasher/, and the build/deploy workflow.
GitHub Actions uses ESP-IDF v6.1 and upstream dependency fetching, publishes
one installer only after a successful build, and creates SHA-256 checksums.

Installer: https://mpuchara.github.io/StackChan_EMO/

The installer writes the ranges listed by ESP-IDF, with headers from its merged
binary; NVS is excluded. Do not select full erase; back up all 16 MB before
flashing. The separate manual merged image at offset 0 can overwrite NVS.
The public source does not include M5Stack production authentication. Official StackChan World pairing and M5Stack service authentication are unsupported in our builds.

Previous main preserved at archive/pre-official-reset-20261206.

## EMO media additions

MUSIC and GEMINI are selectively ported from NicolasChicunque/StackChan `store-v1.5.0` (MIT, f8900a95b61c46976fc9f65a8158291d51355f13), using archived source in this repo. Stock launcher, provisioning, HAL, native AI and server remain untouched. Two new apps append after SETUP, use the built-in face, original EMO RGB565 icons, and their own media bar. GEMINI uses the direct Live WebSocket and does not start the community MCP HTTP bridge. No other community apps are enabled. Gemini API key: SD `/config/gemini.txt` or `/gemini.txt` (key, optional model, optional voice on separate lines); never commit credentials. MUSIC: stream list or SD files; custom radio list `/radio.txt`. Both require runtime tests. The official firmware version string remains unchanged; the site build.json identifies our revision. This does not confer official service compatibility.

## Confirmed upstream authentication limitation

`firmware/main/hal/utils/secret_logic/secret_logic.cpp` has weak placeholder implementations for `generate_handshake_token()` and `generate_auth_token()`. StackChan World expects encrypted identity data; the public implementation returns a fixed placeholder. The exact pairing error is emitted by the exception handler in `app/lib/view/popup/select_blue_device.dart` after decoding the response. M5Stack confirmed that production authentication is not included and no configuration option or published component enables it (https://github.com/m5stack/StackChan/issues/134 and https://github.com/m5stack/StackChan/issues/105). Preserving NVS cannot replace this missing code. For official app compatibility, restore the official firmware via https://burner.m5stack.com/device/stackchan. For an independent EMO build, a separate local provisioning and control path is required. Do not copy production credentials or weaken verification.

## Independent local control

EMO now has a robot-hosted LOCAL portal and Android prototype. See [emo-app/README.md](emo-app/README.md) for Wi-Fi provisioning, security constraints and the versioned API. The launcher no longer blocks on factory app binding. The production M5Stack authentication limitation remains unchanged.
