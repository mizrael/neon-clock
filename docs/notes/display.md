# Display

- Controller is ILI9341 (confirmed: `0xD3` reads `93 41`). Switch it via the `using Panel = ...` line in `src/display.hpp`.
- LovyanGFX's stock ILI9341 init (`0xED`/`0xE8` power-sequence cmds) turns this panel's booster off (`0x0A` = `0x0C`, white screen). `Panel_ILI9341_Mcufriend` uses the minimal MCUFRIEND_kbv sequence instead; `0x0A` must read `9C`.
- Platform pinned to `espressif32@6.10.0` (Arduino 2.0.17): on 9.0.0 (Arduino 3.x) LovyanGFX 1.3.1 sends commands but its DMA pixel writes never reach the panel, leaving it white.
- `tool-esptoolpy@~1.40801.0` is pinned because the platform's esptool 4.5.1 fails over native USB; it needs `intelhex` in the PlatformIO env (`~/.platformio/penv/bin/pip install intelhex`).
- Bus runs at 8 MHz. Readback test (3 runs each) after rewiring with ~10 cm jumpers: 16 MHz corrupt, 10 MHz and 8 MHz clean; 8 MHz keeps one step of margin. With the original ~20 cm jumpers only 8 MHz and below were clean.
- If colors are inverted or swapped, flip `invert` / `rgb_order` in the panel config.
- Shield has resistive touch: XP=GPIO17 (D6), XM=GPIO9 (RS), YP=GPIO8 (WR), YM=GPIO18 (D7), the MCUFRIEND_kbv "XP=6, XM=A2, YP=A1, YM=7" mapping. Read on ADC1 (8/9) only; ADC2 (17/18) reads ~0 here. Press z ≈ 2000-3000, idle < 700.
- Touch calibration (hard-coded in `src/touch.cpp`) at rotation 5 (crosshairs 20px in): TL=(588,3307) TR=(2912,3193) BL=(515,824); X not swapped, raw Y inverted (high at top).
- Touch reads release the LovyanGFX bus (`releaseBus`), drive the shared pins, then `initBus` and re-raise CS (GPIO 10).
- Backlight is hard-wired on this shield class (LED anode to the supply via resistor/transistor, no LCD-side pin), so brightness is software dimming. Real dimming would need a trace cut + PWM GPIO driving the LED via a transistor.
