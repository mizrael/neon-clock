# ESP32-S3 TFT clock

Synthwave alarm clock and internet radio on a MCUFRIEND 2.4" 8-bit parallel TFT shield, driven by an ESP32-S3 N16R8 with LovyanGFX, in a 3D-printed retro TV case.

<img src="docs/photos/assembled-front.jpg" width="320" alt="Clock in its retro TV case">

**[User guide](docs/guide/README.md):** getting started, the clock and web UI, HTTP API, AI agents, casting, notifications and troubleshooting.

## Features

**Clock and alarms**
- WiFi + NTP time, POSIX timezone (`CLOCK_TZ`), date and next alarm on the face
- Up to 6 alarms, each with its own weekdays (none = once) and sound
- Gentle wake-up per alarm: 60 s volume fade-in with a sunrise on screen
- Snooze 9 min or stop, from the clock or the phone
- Kitchen timer: 5/10/15/20/30 min or 1 h presets or any time from 0:10 to 99:59, ±1 min, pause, 6 built-in sounds

**Sounds and voice**
- Alarm sounds: Beep, Chime, Rising, an uploaded MP3/WAV, or a radio station
- Walkie-talkie voice messages from the phone (record or file, up to 30 s)

**Radio and casting**
- Internet radio with up to 32 stations: search as you type, preview without saving, drag to reorder, custom stream URLs
- DLNA/UPnP renderer "Neon Clock" for Android casting apps (BubbleUPnP), switchable
- Play any MP3/AAC/WAV URL via `POST /api/play url=...`
- Alarm beats everything; voice pauses playback; radio and cast stop each other

**Weather**
- Open-Meteo current temperature, icon and today's high/low on the date row and web header
- City search, °C/°F, refresh every 30 min, greyed with its age when stale

**Web control**
- Phone page at `http://<name>.local` (mDNS) or the clock's IP: alarms, timer, radio, voice, settings, with autosave
- 4-digit PIN pairing (default 0000, can be changed or turned off)
- Optional agent token (Bearer) for AI agents, accepted only over HTTPS; off by default, regenerable
- MCP server at `https://<name>.local/mcp` (certificate generated on the clock, pinned by fingerprint) so AI assistants can check status, set timers and alarms, play radio or a URL, and read the weather
- Event webhook (alarm, snooze, timer, radio) to any http(s) URL, ntfy-ready

**Themes**
- Neon Night, Sunset Chrome and Terminal on the clock and the web page; Soft Cards on the web
- One theme setting shared by every phone and the device
- Optional minimal face: just time, date and temperature; tap to show the controls
- Optional animations: scrolling grid and glow, chrome shine, blinking terminal cursor (off by default)

**Settings**
- [Device Settings](docs/guide/clock-ui.md#settings) include display controls, WiFi, TLS pairing and restart
- WiFi setup by scanning a QR code on the clock (soft AP + captive portal); credentials stay in NVS
- Over-the-air updates with automatic rollback of a bad build

## Screenshots

Device frames are read back from the panel's RAM (`GET /api/screenshot`); web shots are the real page. Network name, IP, PIN and city are masked.

| Clock | Minimal | Alarms | Settings | Radio | Timer |
|---|---|---|---|---|---|
| ![Clock face](docs/screenshots/device-clock.png) | ![Minimal face](docs/screenshots/device-minimal.png) | ![Alarm list](docs/screenshots/device-alarms.png) | ![Settings](docs/screenshots/device-settings.png) | ![Radio](docs/screenshots/device-radio.png) | ![Timer](docs/screenshots/device-timer.png) |

| Web alarms | Web timer | Web radio | Web settings |
|---|---|---|---|
| <img src="docs/screenshots/web-alarms.png" width="200"> | <img src="docs/screenshots/web-timer.png" width="200"> | <img src="docs/screenshots/web-radio.png" width="200"> | <img src="docs/screenshots/web-settings.png" width="200"> |

## Models

| Model | Env | Screen | Audio | Status |
|---|---|---|---|---|
| neonclock-24 | `neonclock-24` | 2.4" 320×240 8-bit parallel ILI9341, resistive touch | 1 × MAX98357A (mono mix) | Installed |
| neonclock-40 | `neonclock-40` | 4.0" 480×320 SPI ILI9488, XPT2046 touch, PWM backlight | 2 × MAX98357A (stereo), INMP441 mic | Proposed, not assembled |

Both share one codebase; board code lives in `src/boards/<model>/` and cases in `enclosure/<model>/`.

## Wiring

### neonclock-24 (installed)

The firmware defines the [LCD bus and control pins](src/boards/neonclock-24/board.hpp) and [shared touch pins](src/boards/neonclock-24/touch.cpp).

| Shield | ESP32-S3 |
|---|---|
| LCD_D0..D7 | GPIO 4, 5, 6, 7, 15, 16, 17, 18 |
| LCD_WR | GPIO 8 |
| LCD_RS (DC) | GPIO 9 |
| LCD_CS | GPIO 10 |
| LCD_RST | GPIO 11 |
| LCD_RD | GPIO 12 |
| 5V | 5V (bridge the S3 devkit's IN-OUT pad so this pin carries USB 5V) |
| GND | GND |

MAX98357A amp: DIN → GPIO 40, BCLK → GPIO 42, LRC → GPIO 41, VCC → 5V, GND → GND.

The bus runs at 8 MHz; keep the jumpers short (see [docs/notes/display.md](docs/notes/display.md)). The case is in [enclosure/neonclock-24/](enclosure/neonclock-24/) with print and assembly notes in [docs/notes/enclosure.md](docs/notes/enclosure.md).

### neonclock-40 (proposed)

Not assembled or tested yet. Amp channel resistors and power notes are in the [neonclock-40 guide](docs/guide/neonclock-40.md).

| Part | ESP32-S3 |
|---|---|
| TFT SCK + T_CLK / SDI + T_DIN / T_DO | GPIO 12 / 11 / 13 (TFT SDO not connected) |
| TFT CS / D/C / RESET / LED | GPIO 10 / 9 / 8 / 14 |
| Touch T_CS / T_IRQ | GPIO 15 / 16 |
| Both amps BCLK / LRC / DIN | GPIO 42 / 41 / 40 |
| Left amp SD / right amp SD | VIN / 620 kΩ to VIN (390 kΩ without the breakout's 1 MΩ) |
| Mic SCK / WS / SD (L/R to GND, SD 100 kΩ to GND) | GPIO 4 / 5 / 6 |
| Encoder A / B / SW (reserved) | GPIO 1 / 2 / 21 |

## Setup

1. Flash (below). The clock shows a QR code: scan it with your phone, pick your network and enter its password.
2. Top bar, left to right: bell (alarms), hourglass (timer), radio, gear (Settings).
3. On your phone, open the address shown in Settings and enter the PIN next to it (default 0000). The PIN reset button in Settings sets it back to 0000.
4. In the web Settings tab, search your city for weather and pick a theme.

Timezone is `CLOCK_TZ` in `include/config.h` (POSIX TZ string, default US Eastern). Anyone on the same WiFi can cast to the DLNA renderer, as with any network speaker; turn it off in Settings if you don't want that.

## Multiple clocks

New boards use `neonclock-<4 hex digits>` and the setup network `Clock-Setup-<4 hex digits>`, based on the WiFi MAC. Rename a clock to `bedroom` in web Settings and it answers at `http://bedroom.local`, shows as "Neon Clock (bedroom)" in casting apps and sends its name in webhooks.

After a rename, regenerate the certificate on the clock, [verify it and pair again](docs/guide/mcp.md#connect) before using `https://bedroom.local/mcp`. For OTA, set `CLOCK_HOST=bedroom.local`.

## AI agents (MCP)

Open **Agent access** in web Settings, verify the certificate against the clock and pair with the one-time code from **Settings → TLS**. MCP is served only at `https://<name>.local/mcp`. See [AI agents](docs/guide/mcp.md).

Then ask, for example, "set a 12 minute timer on the clock" or "play the synthwave station". Anyone with the token can control the clock; revoke access in web Settings.

## Notifications (webhook)

In web Settings, enter a webhook URL, switch it on and press ▶ to send a test. The clock POSTs `{"event","time","detail"}` JSON for `alarm_ringing`, `alarm_stopped`, `alarm_snoozed`, `timer_done`, `radio_started` and `radio_stopped`.

For phone push notifications with [ntfy](https://ntfy.sh), use `https://ntfy.sh/<a-long-random-topic>` and subscribe to the same topic in the ntfy app. The topic name is the only secret, so make it hard to guess.

## Flash

To build without flashing, run `pio run -j 2`. The [TLS backport](docs/notes/dependencies.md) requires `curl` and downloads checksum-verified sources on the first build.

```sh
pio run -e neonclock-24 -t upload   # or -e neonclock-40
```

After the first USB flash, update over WiFi using Firmware in web Settings or the [OTA script](docs/notes/ota.md).

## Gallery

| | | |
|---|---|---|
| <img src="docs/photos/assembled-front.jpg" width="240" alt="Assembled, clock face"> | <img src="docs/photos/case-front-off.jpg" width="240" alt="Case front, screen off"> | <img src="docs/photos/case-back.jpg" width="240" alt="Case back with USB-C"> |
| <img src="docs/photos/inside.jpg" width="240" alt="Inside the case"> | <img src="docs/photos/tft-shield.jpg" width="240" alt="MCUFRIEND 2.4 inch TFT shield"> | <img src="docs/photos/esp32-s3.jpg" width="240" alt="ESP32-S3 N16R8 devkit"> |
| <img src="docs/photos/max98357a-amp.jpg" width="240" alt="MAX98357A I2S amp"> | [Radio demo (12 s video, with sound)](docs/photos/clock-radio-demo.mp4) | |

## License

[MIT](LICENSE)
