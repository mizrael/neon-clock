#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace board {
constexpr int WIDTH = 480, HEIGHT = 320, ROTATION = 1, SCALE_NUM = 4, SCALE_DEN = 3;
constexpr int I2S_BCLK = 42, I2S_LRC = 41, I2S_DIN = 40;
constexpr int MIC_SCK = 4, MIC_WS = 5, MIC_SD = 6;
constexpr bool HAS_MIC = true, STEREO = true, PANEL_READBACK = false, BACKLIGHT_PWM = true;
}

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9488 _panel;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Touch_XPT2046 _touch;

 public:
  LGFX() {
    auto b = _bus.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = 40000000;
    b.freq_read = 16000000;
    b.spi_3wire = false;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = 12;
    b.pin_mosi = 11;
    b.pin_miso = 13;
    b.pin_dc = 9;
    _bus.config(b);
    _panel.setBus(&_bus);

    auto p = _panel.config();
    p.pin_cs = 10;
    p.pin_rst = 8;
    p.pin_busy = -1;
    p.panel_width = 320;
    p.panel_height = 480;
    p.readable = false;
    p.invert = false;
    p.rgb_order = false;
    p.dlen_16bit = false;
    p.bus_shared = true;
    _panel.config(p);

    auto l = _light.config();
    l.pin_bl = 14;
    l.invert = false;
    l.freq = 12000;
    l.pwm_channel = 7;
    _light.config(l);
    _panel.setLight(&_light);

    auto t = _touch.config();
    t.x_min = 200;
    t.x_max = 3900;
    t.y_min = 200;
    t.y_max = 3900;
    t.pin_int = 16;
    t.bus_shared = true;
    t.offset_rotation = 0;
    t.spi_host = SPI2_HOST;
    t.freq = 2500000;
    t.pin_sclk = 12;
    t.pin_mosi = 11;
    t.pin_miso = 13;
    t.pin_cs = 15;
    _touch.config(t);
    _panel.setTouch(&_touch);

    setPanel(&_panel);
  }
};
