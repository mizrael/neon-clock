# Display

- [LGFX in board.hpp](../../src/boards/neonclock-24/board.hpp) defines the ILI9341 panel, 8-bit bus, write speed and GPIO mapping. See the [wiring table](../../README.md#wiring) for assembly.
- `Panel_ILI9341_Mcufriend` uses the MCUFRIEND initialization sequence because the stock sequence left this shield white. For boot diagnostics see `printControllerId()` in [main.cpp](../../src/main.cpp). A working panel can also return zeros.
- [platformio.ini](../../platformio.ini) pins the platform, Arduino core, esptool and LovyanGFX. See [dependencies](dependencies.md#local-tls-backport) for the installed build.
- Bus runs at 8 MHz. Readback test (3 runs each) after rewiring with ~10 cm jumpers: 16 MHz corrupt, 10 MHz and 8 MHz clean; 8 MHz keeps one step of margin. With the original ~20 cm jumpers only 8 MHz and below were clean.
- If colors are inverted or swapped, flip `invert` / `rgb_order` in the panel config.
- [board touch.cpp](../../src/boards/neonclock-24/touch.cpp) defines the resistive touch pins and calibration for rotation 5. XP/XM/YP/YM share D6/RS/WR/D7. Read only the ADC1 pins (XM and YP); ADC2 reads near zero here.
- Touch reads release the LovyanGFX bus, drive the shared pins, then call `initBus`. LovyanGFX owns CS.
- Backlight is hard-wired on this shield class (LED anode to the supply via resistor/transistor, no LCD-side pin), so brightness is software dimming. Real dimming would need a trace cut + PWM GPIO driving the LED via a transistor.
- Readback (`/api/screenshot`, controller id) needs `Bus_Parallel8_Readable`: on IDF 6, `gpio_ll_output_disable` no longer routes pins to `SIG_GPIO_OUT_IDX`, so LCD_CAM drives D0–D7 during reads and they return 0. Its `beginRead` routes the data pins to plain GPIO; base `endRead` restores LCD_CAM.
