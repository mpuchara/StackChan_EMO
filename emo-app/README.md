# StackChan EMO – local control v0.1

The robot serves the complete UI directly from its firmware, without CDN or cloud.
Android is a small installable WebView client with a local IPv4 selector and no
JavaScript native bridge. Both clients use the same robot-side API.

## First setup

1. Flash EMO (do not erase all flash; back up first).
2. On the robot choose LOCAL. If there are no saved credentials, join the
   StackChan-EMO-XXXX WPA2 hotspot with the password displayed on the robot.
3. Open http://192.168.4.1:8080 or use 192.168.4.1 in the Android app.
4. Enter the separate 16-hex-character code displayed on the robot. Save your
   2.4 GHz Wi-Fi credentials. The robot restarts and tries to connect; if it
   cannot connect within 35 seconds it starts its setup hotspot again.
5. Rejoin your home Wi-Fi, open LOCAL, and use the new IP and code. Change Wi-Fi
   in SETUP deliberately restarts provisioning.

## MVP contract

- GET / returns HTML/CSS/JS embedded in the robot.
- GET /api/v1/status: IP, setup flag, battery, charging, speaker volume, brightness.
- POST /api/v1/settings: integer volume 0..100 or brightness 5..100.
- POST /api/v1/wifi: SSID/password, only on the WPA2 setup AP; restart follows.
- All API requests require Authorization: Bearer <code shown on robot>.
  The code changes on reboot. No CORS; numeric Host must match the robot IP.
  The LAN connection is HTTP, not encrypted. Use a trusted LAN only; never
  expose port 8080 to WAN. No credentials in the repository or query strings.
- The prototype does not issue servo commands or remote AI/app launch.
  Local HTTP is stopped when the stock AI agent takes over its network lifecycle.
- MUSIC and GEMINI stay in the launcher. Their advanced controls will move into
  the common API incrementally. Native M5Stack service features remain unsupported.

Android source is under android/. The independent GitHub Actions workflow builds a
debug-signed APK artifact. It is not a production-signed release; future debug
builds may require uninstalling the previous APK. No iOS build yet.

## Next phases

Add authenticated device discovery and persistent device pairing, optional TLS
and certificate pinning, then safe movement/face/LED controls, radio stations,
Gemini configuration, and a native UI consuming the same versioned API.
Validate hardware and Wi-Fi lifecycle before expanding remote motion controls.
