# UI

- `src/ui.hpp` is a deliberately tiny in-house kit (icons, `Button`, `label`, `bar`); no LVGL. Grow it only when a screen needs it.
- Screens are a `Screen` enum in `main.cpp`. Clock: bell (alarm) top-left, gear (settings) top-right. Alarm and Settings screens exceed the 2-button rule by design: they are settings screens with +/- pairs.
- Brightness is software dimming: `ui::dim` scales RGB565 foreground colors by level/5 (see display.md for why).
- Clock face renders into a 16-bit sprite in internal RAM (~90 KB), pushed once per second; 8-bit (RGB332) shifted hues at low brightness.
- Touch reads only `releaseBus`/`initBus`; LovyanGFX owns CS (idle high). Polled every 50 ms; `touchPoll` reports Tap or hold-Repeat.
- Navigation back uses `ui::backIcon` (←): Settings, Radio, WiFi setup cancel. ✕ is reserved for "stop" (ringing) and the WiFi-failed marker. The alarm editor exits via ✓ (save).
- Device themes (`Config.theme`, shared with the web page; web-only Soft Cards = Neon on device): palettes in `ui::THEMES` (Neon Night, Sunset Chrome, Terminal). `ui::clear`/`clearRect` paint the 8 px gradient bands instead of black; `ui::dim` = brightness `scale` of the Terminal amber `tint`, so every themed color still dims. Buttons keep geometry; Terminal squares the corners.
- Clock face sprite repaints its own band slice, striped sun, then digits each second (glow = 2 rings of 8 offset Font7 draws; Sunset = dark outline + row-wise chrome recolor via `readPixel` marker; Terminal = scanline rows + rainbow stripe). Grid floor + next-alarm pill are redrawn only when the minute changes. Ringing uses each theme's flat high-contrast palette.
