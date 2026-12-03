# WiFi

- Credentials live in NVS namespace `wifi` (keys `ssid`, `pass`), unencrypted by user decision: no NVS/flash encryption, no eFuses burned. Anyone with the board can read them via USB.
- No stored credentials -> boot goes straight to setup. Credentials are saved only after a successful connect, so a typo never replaces a working network.
- Setup: WPA2 soft AP `Clock-Setup` with a fresh random 12-char password per session, shown only inside the on-screen QR (`WIFI:T:WPA;S:...;P:...;;`). Captive portal (DNS wildcard + redirect) lists networks scanned before the AP starts (rescans on page load if that list was empty).
- SSIDs are HTML-escaped in the portal page (neighbours' SSIDs are untrusted). Passwords are never logged or displayed.
