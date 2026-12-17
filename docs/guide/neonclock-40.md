# neonclock-40 (proposed)

A larger model: 4.0" 480×320 SPI touch screen, stereo speakers and a microphone. **Not assembled yet**: the firmware builds (`pio run -e neonclock-40`), but nothing here has been tested on hardware.

## Parts
- ESP32-S3 N16R8 devkit
- 4.0" 480×320 SPI TFT with XPT2046 resistive touch (board marked KMRTM40045-SPI V2.1)
- 2 × MAX98357A I2S amp, 2 speakers (4–8 Ω)
- INMP441 I2S microphone
- Optional: EC11 rotary encoder (pins reserved, no firmware yet)

## Wiring

| Part | Pin | ESP32-S3 |
|---|---|---|
| TFT | SCK | GPIO 12 |
| TFT | SDI (MOSI) | GPIO 11 |
| TFT | SDO (MISO) | **not connected** |
| TFT | CS | GPIO 10 |
| TFT | D/C | GPIO 9 |
| TFT | RESET | GPIO 8 |
| TFT | LED | GPIO 14 (PWM) |
| TFT | VCC / GND | 5V / GND |
| Touch | T_CLK | GPIO 12 (with SCK) |
| Touch | T_DIN | GPIO 11 (with SDI) |
| Touch | T_DO | GPIO 13 |
| Touch | T_CS | GPIO 15 |
| Touch | T_IRQ | GPIO 16 |
| Both amps | BCLK | GPIO 42 |
| Both amps | LRC | GPIO 41 |
| Both amps | DIN | GPIO 40 |
| Both amps | VIN / GND | 5V / GND |
| Left amp | SD | VIN (5V) directly |
| Right amp | SD | 470 kΩ to VIN |
| Mic | SCK | GPIO 4 |
| Mic | WS | GPIO 5 |
| Mic | SD | GPIO 6 |
| Mic | L/R | GND |
| Mic | VDD / GND | 3V3 / GND |
| Encoder (reserved) | A / B / SW | GPIO 1 / 2 / 21 |

Free: GPIO 7, 17, 18, 38, 39, 47, 48. Avoided: 0, 3, 45, 46 (strapping), 19, 20 (USB), 26–32 (flash), 33–37 (octal PSRAM), 43, 44 (UART0).

## Stereo amps
The MAX98357A picks its channel from the voltage on SD (100 kΩ internal pull-down): above 1.4 V left, 0.77–1.4 V right, 0.16–0.77 V (L+R)/2, below 0.16 V off. Most breakouts also have 1 MΩ from SD to VIN, which gives the mono mix at 5 V.
- **Left amp:** SD straight to VIN, about 5 V.
- **Right amp:** 470 kΩ from SD to VIN. That gives about 1.19 V with the breakout's 1 MΩ, or 0.88 V without it.
- Check with a meter before connecting speakers: the right amp's SD should read 0.9–1.3 V.

Two amps at 5 V can draw over 1 A on loud peaks. Use a 2 A USB supply, and add a 470 µF cap across 5V/GND near the amps if the board browns out.

## Screen
- Display SDO stays unconnected because the panel's SDO doesn't tri-state and would block touch reads on the shared MISO. Screenshots (`/api/screenshot`) return 501 on this model.
- Brightness drives the backlight by PWM instead of dimming colors.
- The UI is the 2.4" layout scaled 4/3 and centered.
