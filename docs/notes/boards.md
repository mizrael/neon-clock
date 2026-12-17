# Boards

- One PlatformIO env per model: `neonclock-24` (installed), `neonclock-40` (proposed, builds only). Each env adds `-Isrc/boards/<model>` and a `build_src_filter` that compiles only its own `src/boards/<model>/`. No `#ifdef` chains.
- `board.hpp` holds the `LGFX` class and `namespace board`: screen size, rotation, I2S pins and capabilities (`HAS_MIC`, `STEREO`, `PANEL_READBACK`, `BACKLIGHT_PWM`).
- `SCALE_NUM/SCALE_DEN` set the UI scale; see [ui](ui.md).
- The board's `touch.cpp` defines `boardTouch()` (raw read + calibration to screen pixels). Tap/repeat/release logic stays shared in `src/touch.cpp`.
- `/api/screenshot` returns 501 when `PANEL_READBACK` is false.
- Enclosures live in `enclosure/<model>/`.
- The env was `esp32-s3-n16r8`. The rename changes only the build directory; NVS, pairing and the TLS certificate are untouched.
- neonclock-40 touch shares the display SPI bus (SCK/MOSI) and owns MISO; the display's SDO stays unconnected because ILI9488 SDO doesn't tri-state. Chosen over separate touch pins: no extra GPIOs, LovyanGFX arbitrates the bus.
- neonclock-40 pins use the SPI2 IO_MUX set (10–13) for clean edges. The panel runs at 20 MHz (ILI9488 4-wire write limit). RGB666 full frame is 460,800 B, about 184 ms; animations push dirty rects only. Try 40 MHz on the bench and keep it only if pixels stay clean.
- Many 4.0" 14-pin SPI modules ship with ST7796S, not ILI9488 (same 55.68 × 83.52 mm glass). If the screen stays white or garbled, swap `Panel_ILI9488` for `Panel_ST7796` in the board's `board.hpp` (RGB565, faster, its SDO tri-states).
