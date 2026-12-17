#include "audio.hpp"

#include <Arduino.h>
#include <Audio.h>
#include <LittleFS.h>
#include <driver/i2s_std.h>
#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>

#include "board.hpp"
#include "stations.hpp"

static const int TONE_RATE = 22050;
static const int PIN_BCLK = board::I2S_BCLK, PIN_LRC = board::I2S_LRC, PIN_DIN = board::I2S_DIN;
static const int16_t MAX_AMPLITUDE = 32767 * 3 / 10;
static constexpr float RADIO_FULL_SCALE = 14.0f;
static const int CHUNK = 256;
static const int AUDIO_URL_LEN = 512;
static volatile uint32_t posSec, durSec;
static volatile bool running;
static const uint32_t DMA_DRAIN_MS = 16 * 512 * 1000 / 16000 + 100;

enum class Mode : uint8_t { Idle, Stream, File, Synth };

struct Cmd {
  enum Type : uint8_t { Play, PlayFile, PlayOnce, Stop, Synth, Tone, Volume, Pause } type;
  uint16_t a;
  uint16_t b;
  char url[AUDIO_URL_LEN];
};

static Audio* player;
static QueueHandle_t queue;
static volatile Mode mode = Mode::Idle;
static volatile bool playing;
static uint8_t volLevel = 5, volMax = 10;
static Synth synthKind;
static uint32_t synthSamples;
static float synthPhase;
static char filePath[AUDIO_URL_LEN];
static uint32_t fileStartedAt;
static bool fileLoop;
static bool pendingLoop;

static constexpr int TONE_BUFFERS = 3, TONE_FRAMES = 128;
static i2s_chan_handle_t toneTx;
static bool toneOn;

static bool initTones() {
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
  channel.dma_desc_num = TONE_BUFFERS;
  channel.dma_frame_num = TONE_FRAMES;
  channel.auto_clear = true;
  i2s_std_config_t config{};
  config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(TONE_RATE);
  config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  config.gpio_cfg = {I2S_GPIO_UNUSED, I2S_GPIO_UNUSED, I2S_GPIO_UNUSED, I2S_GPIO_UNUSED, I2S_GPIO_UNUSED, {}};
  if (i2s_new_channel(&channel, &toneTx, nullptr) != ESP_OK) return false;
  if (i2s_channel_init_std_mode(toneTx, &config) == ESP_OK) return true;
  i2s_del_channel(toneTx);
  return false;
}

static void routeAudio(bool tone) {
  esp_rom_gpio_connect_out_signal(PIN_DIN, tone ? I2S1O_SD_OUT_IDX : I2S0O_SD_OUT_IDX, false, false);
  esp_rom_gpio_connect_out_signal(PIN_LRC, tone ? I2S1O_WS_OUT_IDX : I2S0O_WS_OUT_IDX, false, false);
  esp_rom_gpio_connect_out_signal(PIN_BCLK, tone ? I2S1O_BCK_OUT_IDX : I2S0O_BCK_OUT_IDX, false, false);
}

static bool toneStart() {
  if (toneOn) return true;
  if (i2s_channel_enable(toneTx) != ESP_OK) return false;
  routeAudio(true);
  toneOn = true;
  return true;
}

static void toneEnd() {
  if (!toneOn) return;
  vTaskDelay(pdMS_TO_TICKS(TONE_BUFFERS * TONE_FRAMES * 1000 / TONE_RATE + 3));
  routeAudio(false);
  if (i2s_channel_disable(toneTx) != ESP_OK) Serial.println("Tone stop failed");
  toneOn = false;
}

static float note(float t, float f, float decay, float h2, float h3) {
  if (t < 0 || decay * t > 6) return 0;
  float e = expf(-decay * t), w = 2 * PI * f * t, s = sinf(w);
  float env = t < 0.004f ? t / 0.004f * e : e;
  return env * (s + h2 * e * 2 * s * cosf(w) + (h3 > 0 ? h3 * e * e * sinf(2.76f * w) : 0));
}

static float synthSample() {
  uint32_t n = synthSamples++;
  float now = n / (float)TONE_RATE;
  uint32_t ms = n / (TONE_RATE / 1000);
  float freq = 1000, gain = 0;
  switch (synthKind) {
    case Synth::Beep: {
      uint32_t phase = (ms / 150) % 6;
      gain = phase == 0 || phase == 2 ? 1 : 0;
      break;
    }
    case Synth::Chime: {
      float t = (ms % 2000) / 1000.0f;
      freq = 880;
      gain = expf(-3 * t);
      break;
    }
    case Synth::Bell: {
      float t = fmodf(now, 3.0f), s = 0;
      for (int k = 0; k < 3; k++) s += note(t - k * 0.35f, 880, 2.5f, 0.3f, 0.2f);
      return 0.4f * s;
    }
    case Synth::Marimba: {
      static const float NOTES[] = {523.3f, 659.3f, 784.0f, 1046.5f};
      float t = fmodf(now, 2.0f), s = 0;
      for (int k = 0; k < 4; k++) s += note(t - k * 0.15f, NOTES[k], 7, 0, 0.25f);
      return 0.45f * s;
    }
    case Synth::Ring: {
      float t = fmodf(now, 3.0f);
      if (t > 1.0f || (t > 0.4f && t < 0.6f)) return 0;
      return 0.6f * note(fmodf(t, 0.05f), 1200, 30, 0.2f, 0.3f);
    }
    case Synth::Rising:
      freq = 880;
      gain = (ms % 800) < 400 ? min(1.0f, 0.1f + ms / 30000.0f * 0.9f) : 0;
      break;
  }
  synthPhase += freq / TONE_RATE;
  if (synthPhase >= 1) synthPhase -= 1;
  float s = sinf(2 * PI * synthPhase);
  if (synthKind == Synth::Chime) s = 0.7f * s + 0.3f * sinf(4 * PI * synthPhase);
  return gain * s;
}

static void writeTone(uint16_t freq, uint16_t ms) {
  static int16_t buf[CHUNK * 2];
  int16_t amplitude = (int32_t)MAX_AMPLITUDE * volLevel / volMax;
  uint32_t total = (uint32_t)TONE_RATE * ms / 1000;
  if (!toneStart()) {
    Serial.println("Tone start failed");
    mode = Mode::Idle;
    return;
  }
  float step = 2 * PI * freq / TONE_RATE;
  for (uint32_t i = 0; i < total;) {
    int n = min<uint32_t>(CHUNK, total - i);
    for (int k = 0; k < n; k++, i++) {
      float sample = mode == Mode::Synth ? synthSample() : sinf(step * i);
      buf[2 * k] = buf[2 * k + 1] = amplitude * constrain(sample, -1.0f, 1.0f);
    }
    size_t written, bytes = n * 2 * sizeof(buf[0]);
    if (i2s_channel_write(toneTx, buf, bytes, &written, 50) != ESP_OK || written != bytes) {
      Serial.println("Tone write failed");
      toneEnd();
      mode = Mode::Idle;
      return;
    }
  }
}

static void startFile() {
  toneEnd();
  fileStartedAt = millis();
  player->connecttoFS(LittleFS, filePath);
}

static void toneMode() {
  player->stopSong();
  playing = false;
}

static char pendingUrl[AUDIO_URL_LEN];
static bool pendingIsFile;

static void handle(const Cmd& c) {
  switch (c.type) {
    case Cmd::Play:
    case Cmd::PlayFile:
    case Cmd::PlayOnce:
      strlcpy(pendingUrl, c.url, sizeof pendingUrl);
      pendingIsFile = c.type != Cmd::Play;
      pendingLoop = c.type == Cmd::PlayFile;
      break;
    case Cmd::Stop:
      pendingUrl[0] = 0;
      toneMode();
      toneEnd();
      mode = Mode::Idle;
      break;
    case Cmd::Synth:
      pendingUrl[0] = 0;
      toneMode();
      synthKind = (Synth)c.a;
      synthSamples = 0;
      synthPhase = 0;
      mode = Mode::Synth;
      break;
    case Cmd::Tone:
      if (mode == Mode::Idle) {
        writeTone(c.a, c.b);
        toneEnd();
      }
      break;
    case Cmd::Pause:
      if (mode == Mode::Stream && player->isRunning() == (c.a != 0)) player->pauseResume();
      break;
    case Cmd::Volume:
      volLevel = c.a;
      volMax = c.b;
      player->setVolume(volLevel);
      break;
  }
}

static void task(void*) {
  for (;;) {
    Cmd c;
    while (xQueueReceive(queue, &c, 0) == pdTRUE) handle(c);
    if (pendingUrl[0]) {
      player->stopSong();
      playing = false;
      posSec = durSec = 0;
      if (pendingIsFile) {
        mode = Mode::File;
        fileLoop = pendingLoop;
        strlcpy(filePath, pendingUrl, sizeof filePath);
        startFile();
      } else {
        mode = Mode::Stream;
        toneEnd();
        player->connecttohost(pendingUrl);
      }
      pendingUrl[0] = 0;
    }
    switch (mode) {
      case Mode::Stream:
      case Mode::File:
        player->loop();
        running = player->isRunning();
        playing = running && player->inBufferFilled() > 0;
        posSec = player->getAudioCurrentTime();
        durSec = player->getAudioFileDuration();
        if (mode == Mode::File && !player->isRunning() && millis() - fileStartedAt > 1000) {
          if (fileLoop) {
            startFile();
          } else {
            player->stopSong();
            playing = false;
            vTaskDelay(pdMS_TO_TICKS(DMA_DRAIN_MS));
            mode = Mode::Idle;
          }
        }
        vTaskDelay(1);
        break;
      case Mode::Synth:
        writeTone(0, 50);
        break;
      case Mode::Idle:
        vTaskDelay(pdMS_TO_TICKS(10));
        break;
    }
  }
}

static void send(Cmd::Type type, uint16_t a = 0, uint16_t b = 0, const char* url = nullptr) {
  if (!queue) return;
  Cmd c{type, a, b, {}};
  if (url) strlcpy(c.url, url, sizeof c.url);
  xQueueSend(queue, &c, pdMS_TO_TICKS(100));
}

bool audioBegin() {
  player = new Audio();
  bool ok = player->setPinout(PIN_BCLK, PIN_LRC, PIN_DIN) && initTones();
  player->setVolumeCurve([steps = player->getVolumeSteps()](float fraction) {
    return 40.0f * log10f(fraction * steps / RADIO_FULL_SCALE);
  });
  player->setConnectionTimeout(4000, 8000);
  Audio::audio_info_callback = [](Audio::msg_t m) {
    if (m.e == Audio::evt_info || m.e == Audio::evt_log) Serial.printf("audio: %s\n", m.msg ? m.msg : "");
  };
  queue = xQueueCreate(8, sizeof(Cmd));
  ok = ok && queue && xTaskCreatePinnedToCore(task, "audio", 12288, nullptr, 2, nullptr, 0) == pdPASS;
  Serial.printf("Audio %s, %s (BCLK %d, LRC %d, DIN %d)\n", ok ? "started" : "failed", board::STEREO ? "stereo" : "mono mix", PIN_BCLK, PIN_LRC, PIN_DIN);
  return ok;
}

void audioSetVolume(uint8_t level, uint8_t max) { send(Cmd::Volume, level, max); }
void audioTone(uint16_t freq, uint16_t ms) { send(Cmd::Tone, freq, ms); }
void audioSynth(Synth kind) { send(Cmd::Synth, (uint16_t)kind); }
void audioPlay(const char* url) {
  playing = running = false;
  posSec = durSec = 0;
  send(Cmd::Play, 0, 0, url);
}
void audioPlayFile(const char* path, bool loop) { send(loop ? Cmd::PlayFile : Cmd::PlayOnce, 0, 0, path); }
bool audioIdle() { return mode == Mode::Idle; }
void audioStop() { send(Cmd::Stop); }
bool audioPlaying() { return playing; }
bool audioRunning() { return running && mode == Mode::Stream; }
void audioPause(bool pause) { send(Cmd::Pause, pause ? 1 : 0); }
void audioPosition(uint32_t& pos, uint32_t& dur) {
  pos = posSec;
  dur = durSec;
}
