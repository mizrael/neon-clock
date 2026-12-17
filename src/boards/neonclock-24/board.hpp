#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <hal/gpio_ll.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>

namespace board {
constexpr int WIDTH = 320, HEIGHT = 240, ROTATION = 5, SCALE_NUM = 1, SCALE_DEN = 1;
constexpr int I2S_BCLK = 42, I2S_LRC = 41, I2S_DIN = 40;
constexpr int MIC_SCK = -1, MIC_WS = -1, MIC_SD = -1;
constexpr bool HAS_MIC = false, STEREO = false, PANEL_READBACK = true, BACKLIGHT_PWM = false;
}

struct Panel_ILI9341_Mcufriend : public lgfx::Panel_ILI9341 {
  const uint8_t* getInitCommands(uint8_t listno) const override {
    static constexpr uint8_t list0[] = {
        0xC0, 1, 0x23,
        0xC1, 1, 0x10,
        0xC5, 2, 0x2B, 0x2B,
        0xC7, 1, 0xC0,
        0xB1, 2, 0x00, 0x1B,
        0xB7, 1, 0x07,
        0x11, 0 + CMD_INIT_DELAY, 150,
        0x29, 0 + CMD_INIT_DELAY, 20,
        0xFF, 0xFF,
    };
    return listno == 0 ? list0 : nullptr;
  }
};

struct Bus_Parallel8_Readable : public lgfx::Bus_Parallel8 {
  void beginRead(void) override {
    wait();
    for (int8_t pin : config().pin_data) {
      gpio_ll_output_disable(&GPIO, pin);
      REG_WRITE(GPIO_FUNC0_OUT_SEL_CFG_REG + pin * 4, SIG_GPIO_OUT_IDX);
    }
    lgfx::Bus_Parallel8::beginRead();
  }
};

using Panel = Panel_ILI9341_Mcufriend;

class LGFX : public lgfx::LGFX_Device {
  Panel _panel;
  Bus_Parallel8_Readable _bus;

 public:
  LGFX() {
    auto b = _bus.config();
    b.port = 0;
    b.freq_write = 8000000;
    b.pin_wr = 8;
    b.pin_rd = 12;
    b.pin_rs = 9;
    b.pin_d0 = 4;
    b.pin_d1 = 5;
    b.pin_d2 = 6;
    b.pin_d3 = 7;
    b.pin_d4 = 15;
    b.pin_d5 = 16;
    b.pin_d6 = 17;
    b.pin_d7 = 18;
    _bus.config(b);
    _panel.setBus(&_bus);

    auto p = _panel.config();
    p.pin_cs = 10;
    p.pin_rst = 11;
    p.pin_busy = -1;
    p.panel_width = 240;
    p.panel_height = 320;
    p.readable = true;
    p.invert = false;
    p.rgb_order = false;
    p.dlen_16bit = false;
    p.bus_shared = false;
    _panel.config(p);

    setPanel(&_panel);
  }
};
