# Getting started

## 1. Power on and join WiFi

1. Power the clock over USB-C. A new clock shows a QR code.
2. Scan it with your phone's camera. It joins the clock's setup network `Clock-Setup-xxxx` (xxxx comes from the clock's hardware address).
3. A page opens listing nearby networks. Pick yours and enter its password.
4. The clock connects, sets the time from the internet and shows the clock face.

If the clock can't reach the WiFi later, it shows **WiFi failed** with Retry and Setup buttons. To switch networks, open Settings (gear) and tap the WiFi button.

## 2. Open the phone page and pair

1. On a phone on the same WiFi, open `http://<name>.local`. A new clock is `neonclock-xxxx`, so `http://neonclock-xxxx.local`. The address and PIN are also on the clock: gear → second row.
2. Enter the PIN (default `0000`). The phone stays paired.
3. Change the PIN in web Settings, or switch it off. If you forget it, the reset button next to the PIN on the clock's Settings screen sets it back to `0000`.

If `.local` doesn't open, see [Troubleshooting](troubleshooting.md#local-name-does-not-open).

## 3. Personalise

In the web **Settings** tab:

- **City:** type a city, tap search, pick the right result. Weather appears on the clock face within seconds. Switch °C/°F next to it.
- **Theme:** tap a swatch. Neon Night, Sunset Chrome and Terminal apply to the clock and the page; Soft Cards is web only.
- **Name:** give each clock a short name such as `bedroom`. It then answers at `http://bedroom.local` and shows as "Neon Clock (bedroom)" in casting apps.

Next: [set an alarm on the clock](clock-ui.md#alarms) or [on the web](web-ui.md#alarms).
