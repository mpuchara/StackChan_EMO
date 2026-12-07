# StackChan EMO – local control v0.2

The robot serves the web interface directly. Android displays the same page via
WebView. Connect to the open StackChan-EMO-XXXX hotspot, visit
http://192.168.4.1:8080, then configure home Wi-Fi. No panel code or AP password.
On LAN, use the IP in LOCAL. HTTP is not encrypted. Anyone on the same network
can change settings and operate the robot. Do not expose port 8080 to the Internet.
Open AP exposes Wi-Fi setup traffic to nearby observers. Use it in private.
Numeric Host and same-origin checks mitigate browser cross-origin attacks but
are not authentication. Credentials are not returned by the API.

## Features
- Battery, brightness, speaker volume.
- AVATAR: open from launcher (not from other running apps), select emotion.
- MOVE: absolute yaw -90..90 and pitch 5..55; neutral position and stop.
  The low-level pitch driver also clamps all position commands to 3..55 degrees.
- DANCE: bounded 15-second local movement routine; stop; no music.
- Xiaozhi: server configuration HTTPS URL (empty = upstream default), idle
  shutdown, idle movement, shutdown while charging, optional AI autostart.
  Community activation code UI restored; no automatic foreign firmware upgrade.
  Start AI.AGENT on robot. Local API is stopped during native agent runtime.
- Gemini: reload SD on missing key/error, lower SPI frequency and mount retries,
  no formatting. Config file at /gemini.txt or /config/gemini.txt (FAT32).
- Original M5Stack service pairing remains unsupported.
- Android debug APK via workflow; existing WebView client can render new panel.

All new paths require device tests. API responses acknowledge queued requests;
AVATAR commands require active AVATAR, except opening from the launcher.
