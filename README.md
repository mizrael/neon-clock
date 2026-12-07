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
- Internet radio with station search and custom stream URLs
- DLNA/UPnP renderer "Neon Clock" for Android casting apps (BubbleUPnP), switchable
- Play any MP3/AAC/WAV URL via `POST /api/play url=...`
- Alarm beats everything; voice pauses playback; radio and cast stop each other

**Weather**
- Open-Meteo current temperature, icon and today's high/low on the date row and web header
- City search, °C/°F, refresh every 30 min, greyed with its age when stale

**Web control**
- Phone page at `http://neonclock.local` (mDNS) or the clock's IP: alarms, timer, radio, voice, settings, with autosave
- 4-digit PIN pairing (default 0000, can be changed or turned off)
- Optional agent token (Bearer) for scripts, OTA and AI agents; off by default, regenerable
- MCP server at `/mcp` so AI assistants can check status, set timers and alarms, play radio or a URL, and read the weather
- Event webhook (alarm, snooze, timer, radio) to any http(s) URL, ntfy-ready

**Themes**
- Neon Night, Sunset Chrome and Terminal on the clock and the web page; Soft Cards on the web
- One theme setting shared by every phone and the device
- Optional minimal face: just time, date and temperature; tap to show the controls
- Optional animations: scrolling grid and glow, chrome shine, blinking terminal cursor (off by default)

**Settings**
- Scrolling device Settings: WiFi, address and PIN, volume, brightness, theme, DLNA, restart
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

## Wiring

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

The bus runs at 8 MHz; keep the jumpers short (see [docs/notes/display.md](docs/notes/display.md)). The case is in [enclosure/](enclosure/) with print and assembly notes in [docs/notes/enclosure.md](docs/notes/enclosure.md).

## Setup

1. Flash (below). The clock shows a QR code: scan it with your phone, pick your network and enter its password.
2. Top bar, left to right: bell (alarms), hourglass (timer), radio, gear (Settings).
3. On your phone, open `http://neonclock.local` (or the address shown in Settings) and enter the PIN shown next to it (default 0000). The PIN reset button in Settings sets it back to 0000.
4. In the web Settings tab, search your city for weather and pick a theme.

Timezone is `CLOCK_TZ` in `include/config.h` (POSIX TZ string, default US Eastern). Anyone on the same WiFi can cast to the DLNA renderer, as with any network speaker; turn it off in Settings if you don't want that.

## Multiple clocks

Every clock has a network name. A new board starts as `neonclock-<4 hex digits>` (from its MAC), so two clocks never clash; rename it in web Settings (Name) to something like `bedroom`, and it answers at `http://bedroom.local`, shows as "Neon Clock (bedroom)" in casting apps, and sends its name in webhooks. The WiFi setup network is `Clock-Setup-<4 hex digits>`. For OTA and agents, point at the right one: `CLOCK_HOST=bedroom.local pio run -e ota -t upload`, and use `http://bedroom.local/mcp`.

## AI agents (MCP)

Turn on **Agent access** in web Settings and copy the token. The clock speaks MCP over Streamable HTTP at `http://neonclock.local/mcp`.

Copilot CLI, `~/.copilot/mcp-config.json` (or `/mcp add`):

```json
{
  "mcpServers": {
    "neon-clock": {
      "type": "http",
      "url": "http://neonclock.local/mcp",
      "headers": { "Authorization": "Bearer <token>" },
      "tools": ["*"]
    }
  }
}
```

VS Code, `.vscode/mcp.json` (prompts for the token once):

```json
{
  "inputs": [{ "type": "promptString", "id": "neon-token", "description": "Neon Clock agent token", "password": true }],
  "servers": {
    "neon-clock": {
      "type": "http",
      "url": "http://neonclock.local/mcp",
      "headers": { "Authorization": "Bearer ${input:neon-token}" }
    }
  }
}
```

Claude Desktop, through the `mcp-remote` bridge:

```json
{
  "mcpServers": {
    "neon-clock": {
      "command": "npx",
      "args": ["mcp-remote", "http://neonclock.local/mcp", "--allow-http", "--header", "Authorization:${AUTH}"],
      "env": { "AUTH": "Bearer <token>" }
    }
  }
}
```

Then ask, for example, "set a 12 minute timer on the clock" or "play the synthwave station". Anyone with the token can control the clock; regenerate it in Settings to revoke.

## Notifications (webhook)

In web Settings, enter a webhook URL, switch it on and press ▶ to send a test. The clock POSTs `{"event","time","detail"}` JSON for `alarm_ringing`, `alarm_stopped`, `alarm_snoozed`, `timer_done`, `radio_started` and `radio_stopped`.

For phone push notifications with [ntfy](https://ntfy.sh), use `https://ntfy.sh/<a-long-random-topic>` and subscribe to the same topic in the ntfy app. The topic name is the only secret, so make it hard to guess.

## Flash

```sh
~/.platformio/penv/bin/pip install intelhex
~/.platformio/penv/bin/pio run -t upload -t monitor
```

After the first USB flash, update over WiFi: `CLOCK_TOKEN=<token> pio run -e ota -t upload` (host defaults to `neonclock.local`; set `CLOCK_HOST` for another clock), or use Firmware in web Settings. See [docs/notes/ota.md](docs/notes/ota.md).

The serial monitor prints the controller ID on boot; see [docs/notes/display.md](docs/notes/display.md).

## Gallery

| | | |
|---|---|---|
| <img src="docs/photos/assembled-front.jpg" width="240" alt="Assembled, clock face"> | <img src="docs/photos/case-front-off.jpg" width="240" alt="Case front, screen off"> | <img src="docs/photos/case-back.jpg" width="240" alt="Case back with USB-C"> |
| <img src="docs/photos/inside.jpg" width="240" alt="Inside the case"> | <img src="docs/photos/tft-shield.jpg" width="240" alt="MCUFRIEND 2.4 inch TFT shield"> | <img src="docs/photos/esp32-s3.jpg" width="240" alt="ESP32-S3 N16R8 devkit"> |
| <img src="docs/photos/max98357a-amp.jpg" width="240" alt="MAX98357A I2S amp"> | [Radio demo (12 s video, with sound)](docs/photos/clock-radio-demo.mp4) | |

## License

[MIT](LICENSE)
