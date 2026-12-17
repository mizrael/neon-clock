#include "mic.hpp"

#include <Arduino.h>
#include <driver/i2s_std.h>

#include <atomic>

#include "board.hpp"

static const int RATE = 16000, FRAMES = RATE / 10;
static const float SILENT_DB = -120;
static i2s_chan_handle_t rx;
static int32_t* samples;
static std::atomic<float> level{SILENT_DB};

static void task(void*) {
  for (;;) {
    size_t got = 0;
    if (i2s_channel_read(rx, samples, FRAMES * sizeof samples[0], &got, 500) != ESP_OK || !got) {
      level = SILENT_DB;
      continue;
    }
    size_t n = got / sizeof samples[0];
    double sum = 0;
    for (size_t i = 0; i < n; i++) {
      double s = (samples[i] >> 8) / 8388608.0;
      sum += s * s;
    }
    double rms = sqrt(sum / n);
    level = rms > 1e-6 ? 20 * log10(rms) : SILENT_DB;
  }
}

bool micBegin() {
  if (!board::HAS_MIC) return false;
  samples = (int32_t*)ps_malloc(FRAMES * sizeof samples[0]);
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
  i2s_std_config_t config{};
  config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE);
  config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
  config.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;
  config.gpio_cfg = {I2S_GPIO_UNUSED, (gpio_num_t)board::MIC_SCK, (gpio_num_t)board::MIC_WS, I2S_GPIO_UNUSED, (gpio_num_t)board::MIC_SD, {}};
  bool ok = samples && i2s_new_channel(&channel, nullptr, &rx) == ESP_OK;
  ok = ok && i2s_channel_init_std_mode(rx, &config) == ESP_OK && i2s_channel_enable(rx) == ESP_OK;
  ok = ok && xTaskCreatePinnedToCore(task, "mic", 4096, nullptr, 1, nullptr, 0) == pdPASS;
  if (!ok && rx) {
    i2s_channel_disable(rx);
    i2s_del_channel(rx);
    rx = nullptr;
  }
  if (!ok) {
    free(samples);
    samples = nullptr;
  }
  Serial.printf("Mic %s (SCK %d, WS %d, SD %d)\n", ok ? "started" : "failed", board::MIC_SCK, board::MIC_WS, board::MIC_SD);
  return ok;
}

float micLevel() { return level; }
