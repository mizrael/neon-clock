# ESP32-S3 TFT clock

WiFi + NTP clock on a MCUFRIEND 2.4" 8-bit parallel TFT shield, driven by an ESP32-S3 N16R8 with LovyanGFX.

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

## Setup

Flash, then scan the QR code on the clock with your phone, pick your network and enter its password. Gear (top-right) opens Settings: WiFi, volume, brightness. Bell (top-left) lists up to 6 alarms, each with its own weekdays (none = once) and sound (Beep, Chime, Rising, your uploaded MP3/WAV, or a station); when it rings, Zz snoozes 9 min and ✕ stops. Radio (top-center) plays internet radio. Your phone can control everything (alarm, sounds, radio, volume, brightness, stations, custom sound): open the IP shown in Settings and enter the PIN shown next to it (default 0000; change it or turn it off on the page). The bottom-left button in Settings resets the PIN to 0000. "Voice message" on the page sends a short recording (M4A/MP3/WAV, ≤30 s) that the clock plays right away. Android casting apps (e.g. BubbleUPnP) see the clock as a DLNA speaker named "Neon Clock" on the same WiFi. Timezone is `CLOCK_TZ` in `include/config.h` (POSIX TZ string, default US Eastern).

## Flash

```sh
~/.platformio/penv/bin/pip install intelhex
~/.platformio/penv/bin/pio run -t upload -t monitor
```

The serial monitor prints the controller ID on boot; see [docs/notes/display.md](docs/notes/display.md).
