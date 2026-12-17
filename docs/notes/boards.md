# Boards

- One PlatformIO env per model: `neonclock-24` (installed). Each env adds `-Isrc/boards/<model>` and a `build_src_filter` that compiles only its own `src/boards/<model>/`. No `#ifdef` chains.
- `board.hpp` holds the `LGFX` class and `namespace board`: screen size, rotation, I2S pins and capabilities (`HAS_MIC`, `STEREO`, `PANEL_READBACK`, `BACKLIGHT_PWM`).
- The board's `touch.cpp` defines `boardTouch()` (raw read + calibration to screen pixels). Tap/repeat/release logic stays shared in `src/touch.cpp`.
- `/api/screenshot` returns 501 when `PANEL_READBACK` is false.
- Enclosures live in `enclosure/<model>/`.
- The env was `esp32-s3-n16r8`. The rename changes only the build directory; NVS, pairing and the TLS certificate are untouched.
