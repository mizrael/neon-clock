#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include <utility>

#include "alarm.hpp"
#include "app.hpp"
#include "audio.hpp"
#include "auth.hpp"
#include "config.h"
#include "board.hpp"
#include "dlna.hpp"
#include "sounds.hpp"
#include "stations.hpp"
#include "store.hpp"
#include "https.hpp"
#include "mic.hpp"
#include "tls.hpp"
#include "touch.hpp"
#include "ui.hpp"
#include "version.hpp"
#include "weather.hpp"
#include "webhook.hpp"
#include "web.hpp"
#include "wifi_setup.hpp"

#include <esp_ota_ops.h>

using layout::S;
using layout::X;

static LGFX lcd;
static LGFX_Sprite face(&lcd);
static LGFX_Sprite floorStrip(&lcd);

enum class Screen { Clock, Settings, AlarmList, AlarmEdit, Ringing, Radio, Timer, TimerSet, TimerRing, Updating, Error };
enum class TimerState : uint8_t { Off, Running, Paused, Ringing };
static TimerState timerState;
static uint32_t kitchenEnd, timerLeft, timerRingStart, timerShown;
static bool timerBadge;
static const uint16_t TIMER_PRESETS[] = {5, 10, 15, 20, 30, 60};
static const char* const TIMER_LABELS[] = {"5", "10", "15", "20", "30", "1h"};
static const char* const TIMER_SOUNDS[TIMER_SOUND_COUNT] = {"Beep", "Chime", "Rising", "Bell", "Marimba", "Ring"};
static const uint32_t TIMER_PREVIEW_MS = 3000;
static const uint32_t TIMER_RING_MS = 120000, TIMER_MIN_S = 10, TIMER_MAX_S = 99 * 60 + 59, TIMER_MAX_MS = TIMER_MAX_S * 1000;
static uint32_t customSec = 180;
static Screen screen;
static Config cfg;
static AlarmList alarms;
static AlarmEntry editAlarm;
static int editIndex;
static int ringingIndex = -1;
static bool deleteArmed;
static uint32_t restartArmedAt, certArmedAt, rebootAt;
static void rebootTick();
static void markFirmwareValid();
static Screen pressScreen;
static int lastNextMinute = -1;
static Alarm alarmClock;
static StationList stations;
static bool radioOn;
static bool ringStreamed;
static uint32_t previewUntil;
static uint32_t pinFlashUntil;
static uint32_t voiceStart;
static bool voiceHeard;
static uint32_t voiceFailUntil;
static String voiceStatus = "None yet";
static bool voiceResumeRadio;
static bool castOn, castPaused, castHeard, voiceResumeCast;
static uint32_t castStart, castLastHeard;
static String castUrl, castTitle;
static bool castDlna = true;
static const uint32_t CAST_START_MS = 15000, CAST_END_MS = 1500, CAST_MIDFILE_MS = 8000, CAST_LIVE_MS = 10000;
static const uint32_t VOICE_MAX_MS = 35000;
static const int8_t SOUND_BEEP = -1, SOUND_CHIME = -2, SOUND_RISING = -3, SOUND_CUSTOM = -4;
static const uint32_t PREVIEW_MS = 8000;
static uint32_t lastHeard;
static int lastRadioMinute = -1;
static const uint32_t STREAM_GRACE_MS = 10000;
static time_t ringStart;
static bool ringGentle;
static uint32_t ringMs, ringDrawn;
static char ringLabel[8];
static const uint32_t FADE_MS = 60000;
static time_t lastDrawn;
static const time_t TIME_VALID = 1700000000;
static const time_t RING_SECONDS = 10 * 60;

static const ui::Button retryBtn{20, 170, 120, 56, ui::retryIcon, TFT_YELLOW};
static const ui::Button setupBtn{180, 170, 120, 56, ui::wifiIcon, TFT_CYAN};

static const ui::Button gearBtn{264, 0, 56, 56, ui::gearIcon, TFT_LIGHTGREY};

static const int SET_HDR = 44, SET_ROW = 48, SET_ROWS = 11, SET_VIEW = 240 - SET_HDR, SET_MAX = SET_ROWS * SET_ROW - SET_VIEW;
static const int DRAG_DEADZONE = 8;
static int setScroll, pressX, pressY, pressScroll;
static bool dragging;
static const char* const THEME_NAMES[] = {"Neon Night", "Sunset Chrome", "Terminal", "Soft Cards"};
static const ui::Button setBackBtn{0, 0, 64, 44, ui::backIcon, TFT_WHITE};
static const ui::Button rowLeftBtn{200, 2, 52, 44, ui::minusIcon, TFT_WHITE};
static const ui::Button rowRightBtn{262, 2, 52, 44, ui::plusIcon, TFT_WHITE};

static const ui::Button hourUpBtn{64, 0, 80, 34, ui::plusIcon, TFT_WHITE};
static const ui::Button minUpBtn{176, 0, 80, 34, ui::plusIcon, TFT_WHITE};
static const ui::Button hourDownBtn{64, 86, 80, 34, ui::minusIcon, TFT_WHITE};
static const ui::Button minDownBtn{176, 86, 80, 34, ui::minusIcon, TFT_WHITE};
static const ui::Button doneBtn{214, 188, 96, 50, ui::checkIcon, TFT_GREEN};
static const int DAYS_Y = 126, DAYS_H = 30, DAY_W = 45;
static const int ROW_H = 32;
static const ui::Button listBackBtn{10, 196, 120, 42, ui::backIcon, TFT_WHITE};
static const ui::Button addAlarmBtn{190, 196, 120, 42, ui::plusIcon, TFT_GREEN};

static const ui::Button snoozeBtn{10, 140, 145, 90, ui::snoozeIcon, TFT_CYAN};
static const ui::Button stopBtn{165, 140, 145, 90, ui::closeIcon, TFT_RED};

static const ui::Button prevBtn{10, 110, 90, 64, ui::prevIcon, TFT_WHITE};
static const ui::Button nextBtn{220, 110, 90, 64, ui::nextIcon, TFT_WHITE};
static const ui::Button radioCloseBtn{100, 186, 120, 50, ui::backIcon, TFT_WHITE};

static uint16_t alarmColor(bool on) { return on ? TFT_YELLOW : TFT_DARKGREY; }

static bool anyAlarmOn() {
  for (int i = 0; i < alarms.count; i++)
    if (alarms.items[i].on) return true;
  return false;
}

static ui::Button upBtn() { return {200, 0, 56, 44, ui::upIcon, (uint16_t)(setScroll > 0 ? TFT_CYAN : TFT_DARKGREY)}; }
static ui::Button downBtn() { return {262, 0, 56, 44, ui::downIcon, (uint16_t)(setScroll < SET_MAX ? TFT_CYAN : TFT_DARKGREY)}; }
static ui::Button rowBtn(const ui::Button& b, ui::Icon icon, uint16_t color) { return {b.x, b.y, b.w, b.h, icon, color}; }
static ui::Button bellBtn() { return {0, 0, 56, 56, ui::bellIcon, alarmColor(anyAlarmOn())}; }
static ui::Button rowToggleBtn(int i) { return {250, (int16_t)(i * ROW_H + 1), 66, ROW_H - 2, ui::bellIcon, alarmColor(alarms.items[i].on)}; }
static ui::Button trashBtn() { return {112, 188, 96, 50, ui::trashIcon, (uint16_t)(deleteArmed ? TFT_RED : TFT_LIGHTGREY)}; }
static ui::Button soundBtn() {
  ui::Icon icon = editAlarm.sound >= 0 ? ui::radioIcon : editAlarm.sound == SOUND_CUSTOM ? ui::noteIcon : ui::bellIcon;
  return {10, 188, 96, 50, icon, TFT_CYAN};
}
static ui::Button gentleBtn() { return {262, 36, 54, 48, ui::sunriseIcon, (uint16_t)(editAlarm.gentle ? TFT_YELLOW : TFT_DARKGREY)}; }
static ui::Button timerBtn() { return {88, 0, 56, 56, ui::hourglassIcon, (uint16_t)(timerState != TimerState::Off ? TFT_YELLOW : TFT_LIGHTGREY)}; }
static ui::Button timerPauseBtn() { return {115, 112, 90, 56, timerState == TimerState::Paused ? ui::playIcon : ui::pauseIcon, TFT_CYAN}; }
static const ui::Button timerMinusBtn{10, 112, 90, 56, ui::minusIcon, TFT_WHITE};
static const ui::Button timerPlusBtn{220, 112, 90, 56, ui::plusIcon, TFT_WHITE};
static const ui::Button timerBackBtn{10, 190, 120, 46, ui::backIcon, TFT_WHITE};
static const ui::Button timerCancelBtn{190, 190, 120, 46, ui::closeIcon, TFT_RED};
static const ui::Button timerStartBtn{190, 190, 120, 46, ui::playIcon, TFT_GREEN};
static const ui::Button timerSoundBtn{150, 190, 160, 46, ui::noteIcon, TFT_CYAN};
static const ui::Button timerStopBtn{60, 140, 200, 90, ui::closeIcon, TFT_RED};
static ui::Button radioBtn() { return {176, 0, 56, 56, ui::radioIcon, (uint16_t)(radioOn || castOn ? TFT_GREEN : TFT_LIGHTGREY)}; }
static ui::Button playBtn() { return {115, 110, 90, 64, radioOn || castOn ? ui::stopIcon : ui::playIcon, TFT_GREEN}; }

static bool pinIsDefault() { return authEnabled() && authPin() == "0000"; }

static const Station* station(int index) { return index >= 0 && index < stations.count ? &stations.items[index] : nullptr; }

static const char* soundName(int8_t sound) {
  if (const Station* s = station(sound)) return s->name;
  switch (sound) {
    case SOUND_CHIME: return "Chime";
    case SOUND_RISING: return "Rising";
    case SOUND_CUSTOM: return "Custom";
    default: return "Beep";
  }
}

static int8_t nextSound(int8_t sound) {
  if (sound == SOUND_BEEP || sound == SOUND_CHIME) return sound - 1;
  if (sound == SOUND_RISING && !customSoundPath().isEmpty()) return SOUND_CUSTOM;
  int8_t next = sound < 0 ? 0 : sound + 1;
  return next < stations.count ? next : SOUND_BEEP;
}

static void refreshScreen();

static void dropCast() {
  castOn = false;
  castPaused = false;
  voiceResumeCast = false;
}

static bool startSound(int8_t sound) {
  voiceStart = 0;
  voiceResumeRadio = false;
  dropCast();
  const Station* s = station(sound);
  if (s && WiFi.status() == WL_CONNECTED) {
    audioPlay(s->url);
    return true;
  }
  String path = sound == SOUND_CUSTOM ? customSoundPath() : String();
  if (!path.isEmpty()) {
    audioPlayFile(path.c_str());
    return true;
  }
  audioSynth(sound == SOUND_CHIME ? Synth::Chime : sound == SOUND_RISING ? Synth::Rising : Synth::Beep);
  return false;
}

static void stopPreview() {
  if (!previewUntil) return;
  previewUntil = 0;
  audioStop();
}

static void printId(uint8_t cmd) {
  uint32_t v = lcd.getPanel()->readCommand(cmd, 0, 4);
  Serial.printf("LCD id 0x%02X: %02X %02X %02X %02X\n", cmd, (unsigned)(v & 0xFF), (unsigned)((v >> 8) & 0xFF),
                (unsigned)((v >> 16) & 0xFF), (unsigned)(v >> 24));
}

static void printControllerId() {
  printId(0x04);
  printId(0xD3);
  printId(0x0A);
  printId(0x09);
}

static void setBrightness(uint8_t level) {
  static const uint8_t BACKLIGHT[BRIGHTNESS_MAX] = {8, 32, 80, 160, 255};
  ui::brightness() = level;
  if (board::BACKLIGHT_PWM) lcd.setBrightness(BACKLIGHT[constrain(level, 1, BRIGHTNESS_MAX) - 1]);
}

static const int FACE_Y = 56;

static void glowText(lgfx::LovyanGFX& g, const char* text, int x, int y, uint16_t color, int radius) {
  bool outline = radius < 0;
  int r = outline ? -radius : radius;
  for (int ring = r; ring >= 1; ring -= 2) {
    g.setTextColor(ui::scale(outline ? color : ui::lerp(0, color, ring == r ? 3 : 6, 10)));
    for (int dx = -1; dx <= 1; dx++)
      for (int dy = -1; dy <= 1; dy++)
        if (dx || dy) g.drawString(text, x + dx * S(ring), y + dy * S(ring));
  }
}

static void chromeDigits(LGFX_Sprite& g, int x0, int y0, int w, int h, uint16_t marker, int shineX = -1000) {
  uint16_t gold = ui::scale(ui::rgb(255, 210, 63)), white = ui::scale(0xFFFF);
  for (int y = 0; y < h; y++) {
    int f = y * 100 / h;
    uint16_t c = f < 45 ? ui::rgb(255, 255, 255) : f < 50 ? ui::rgb(127, 214, 255) : f < 54 ? ui::rgb(29, 58, 107)
                                                     : ui::lerp(ui::rgb(180, 210, 255), ui::rgb(233, 243, 255), f - 54, 46);
    c = ui::scale(c);
    int band = shineX - y * 2 / 5;
    for (int x = x0; x < x0 + w; x++) {
      if (g.readPixel(x, y0 + y) != marker) continue;
      int d = x - band;
      g.drawPixel(x, y0 + y, d >= S(4) && d < S(8) ? white : d >= 0 && d < S(12) ? gold : c);
    }
  }
}

static void formatAlarm(char* buf, size_t n, const AlarmEntry& a) { snprintf(buf, n, "%02u:%02u", a.hour, a.minute); }

static char nextAlarmText[16];
static bool iconsShown;
static uint32_t iconsUntil;
static const uint32_t ICONS_MS = 8000;
static bool iconsHidden() { return cfg.minimalFace && !iconsShown; }
static float floorPhase;
static void floorOverlays(lgfx::LovyanGFX& g, int dy);

static void drawFloor() {
  if (!floorStrip.getBuffer()) {
    ui::grid(lcd, S(200), board::HEIGHT);
    return floorOverlays(lcd, 0);
  }
  if (ui::theme().decor) ui::grid(floorStrip, 0, S(40), floorPhase);
  else ui::background(floorStrip, 0, 0, floorStrip.width(), floorStrip.height(), S(200));
  floorOverlays(floorStrip, -200);
  floorStrip.pushSprite(0, S(200));
}

static void drawNextAlarm(time_t now) {
  time_t at;
  nextAlarmText[0] = 0;
  if (now >= TIME_VALID && nextAlarm(alarms, now, at)) {
    struct tm a, n;
    localtime_r(&at, &a);
    localtime_r(&now, &n);
    strftime(nextAlarmText, sizeof nextAlarmText, a.tm_yday == n.tm_yday && a.tm_year == n.tm_year ? "%H:%M" : "%a %H:%M", &a);
  }
  drawFloor();
}

static int toUnit(float c) { return lroundf(cfg.fahrenheit ? c * 9 / 5 + 32 : c); }

static void drawWeather(lgfx::LovyanGFX& g, int y) {
  const Weather& w = weatherNow();
  uint32_t age = (millis() - w.at) / 1000;
  bool stale = age > 3600;
  uint16_t text = stale ? TFT_DARKGREY : ui::theme().text;
  char hl[16], temp[8];
  if (stale) snprintf(hl, sizeof hl, "%luh old", (unsigned long)(age / 3600));
  else snprintf(hl, sizeof hl, "%d/%d", toUnit(w.hi), toUnit(w.lo));
  snprintf(temp, sizeof temp, "%d", toUnit(w.temp));
  ui::font(g, &fonts::Font2);
  int x = X(312) - g.textWidth(hl);
  if (iconsHidden()) x = X(320);
  else ui::smallLabel(g, hl, x, y, middle_left, stale ? TFT_DARKGREY : ui::theme().accent);
  ui::font(g, &fonts::FreeSansBold12pt7b);
  int tx = x - S(10) - g.textWidth(temp);
  g.setTextDatum(middle_left);
  g.setTextColor(ui::dim(text));
  g.drawString(temp, tx, y);
  g.drawCircle(tx + g.textWidth(temp) + S(3), y - S(8), S(2), ui::dim(text));
  ui::weatherIcon(g, tx - S(16), y, w.code, w.day, stale);
}

static String topRowShown;

static void drawTopRow(bool force) {
  time_t t = time(nullptr);
  struct tm now;
  localtime_r(&t, &now);
  char date[24];
  strftime(date, sizeof date, "%a %d %b", &now);
  const Weather& w = weatherNow();
  String sig = String(date) + (w.valid ? String(toUnit(w.temp)) + "/" + String(w.code) + "/" + String((millis() - w.at) / 3600000) : String("-")) + ui::themeIndex() +
               ui::brightness();
  if (!force && sig == topRowShown) return;
  topRowShown = sig;
  ui::clearRect(lcd, 0, 0, lcd.width(), S(FACE_Y));
  int y = S(FACE_Y / 2);
  ui::font(lcd, &fonts::FreeSans12pt7b);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(ui::dim(ui::theme().text));
  lcd.drawString(date, X(8), y);
  if (w.valid) drawWeather(lcd, y);
  if (ui::theme().amber)
    for (int yy = 0; yy < S(FACE_Y); yy += S(3)) lcd.drawFastHLine(0, yy, lcd.width(), TFT_BLACK);
}

static void drawTopBar() {
  if (iconsHidden()) return drawTopRow(true);
  ui::clearRect(lcd, 0, 0, lcd.width(), S(FACE_Y));
  bellBtn().draw(lcd);
  radioBtn().draw(lcd);
  timerBtn().draw(lcd);
  gearBtn.draw(lcd);
}

static void tickClock(time_t t);

static void setIcons(bool shown) {
  iconsUntil = millis() + ICONS_MS;
  if (shown == iconsShown) return;
  iconsShown = shown;
  if (screen != Screen::Clock || !cfg.minimalFace) return;
  drawTopBar();
  drawFloor();
  lastDrawn = 0;
  if (time(nullptr) >= TIME_VALID) tickClock(time(nullptr));
}

static void showClock() {
  screen = Screen::Clock;
  lastDrawn = 0;
  ui::clear(lcd);
  drawTopBar();
  lastNextMinute = -1;
  timerBadge = true;
}

static void showError() {
  screen = Screen::Error;
  ui::clear(lcd);
  ui::wifiIcon(lcd, lcd.width() / 2, S(50), ui::dim(TFT_RED));
  ui::closeIcon(lcd, lcd.width() / 2 + S(28), S(66), ui::dim(TFT_RED));
  ui::label(lcd, "WiFi failed", lcd.width() / 2, S(115));
  retryBtn.draw(lcd);
  setupBtn.draw(lcd);
}

static void shiftIndex(int8_t& index, int removed, int8_t fallback) {
  if (index == removed) index = fallback;
  else if (index > removed) index--;
}

static void drawStation();
static void drawAlarmSound();

static void playRadio();

static void showRadio();

static void stationRemoved(int i) {
  bool wasCurrent = i == cfg.radioIndex;
  int8_t radio = cfg.radioIndex;
  shiftIndex(radio, i, 0);
  cfg.radioIndex = radio;
  for (int k = 0; k < alarms.count; k++) shiftIndex(alarms.items[k].sound, i, -1);
  shiftIndex(editAlarm.sound, i, -1);
  saveConfig(cfg);
  saveAlarms(alarms);
  if (wasCurrent && radioOn) playRadio();
  if (screen == Screen::Radio) showRadio();
  if (screen == Screen::AlarmEdit) drawAlarmSound();
}

static void moveIndex(int8_t& index, int from, int to) {
  if (index == from) index = to;
  else if (from < to && index > from && index <= to) index--;
  else if (from > to && index >= to && index < from) index++;
}

static void stationMoved(int from, int to) {
  int8_t radio = cfg.radioIndex;
  moveIndex(radio, from, to);
  cfg.radioIndex = radio;
  for (int k = 0; k < alarms.count; k++) moveIndex(alarms.items[k].sound, from, to);
  moveIndex(editAlarm.sound, from, to);
  saveConfig(cfg);
  saveAlarms(alarms);
  if (screen == Screen::Radio) drawStation();
  if (screen == Screen::AlarmEdit) drawAlarmSound();
}

static void connected() {
  configTzTime(CLOCK_TZ, NTP_SERVER);
  WiFi.setSleep(false);
  authBegin();
  if (!tlsKey() && !tlsBegin(cfg.name)) Serial.println("HTTPS identity unavailable");
  webBegin();
  showClock();
}

static void setupFlow(bool cancellable);

static void connectStored() {
  String ssid, pass;
  if (!loadCreds(ssid, pass)) return setupFlow(false);
  ui::connecting(lcd);
  if (connectWifi(ssid, pass)) return connected();
  showError();
}

static void setupFlow(bool cancellable) {
  audioStop();
  radioOn = false;
  webStop();
  switch (runSetup(lcd, cancellable)) {
    case SetupResult::Connected: return connected();
    case SetupResult::Failed: return showError();
    case SetupResult::Cancelled: return connectStored();
  }
}

static void drawSettingsRow(lgfx::LovyanGFX& g, int row, int top) {
  int cy = top + S(SET_ROW / 2);
  switch (row) {
    case 0: {
      String ssid, pass;
      loadCreds(ssid, pass);
      const unsigned SSID_MAX = layout::SCALED ? 11 : 13;
      if (ssid.length() > SSID_MAX) ssid = ssid.substring(0, SSID_MAX - 1) + "~";
      ui::wifiIcon(g, X(24), cy - S(4), ui::dim(WiFi.status() == WL_CONNECTED ? TFT_GREEN : TFT_RED));
      ui::label(g, ssid.c_str(), X(52), cy, middle_left);
      rowBtn(rowRightBtn, ui::wifiIcon, TFT_CYAN).draw(g, top);
      break;
    }
    case 1: {
      uint16_t c = pinFlashUntil ? TFT_YELLOW : TFT_CYAN;
      ui::lockIcon(g, X(24), cy, ui::dim(ui::rgb(255, 42, 109)));
      ui::smallLabel(g, WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "-", X(52), cy - S(9), middle_left, c);
      ui::smallLabel(g, ("PIN " + (authEnabled() ? authPin() : String("off"))).c_str(), X(52), cy + S(9), middle_left, c);
      if (!pinIsDefault()) rowBtn(rowRightBtn, ui::retryIcon, TFT_YELLOW).draw(g, top);
      break;
    }
    case 2:
    case 3: {
      bool vol = row == 2;
      (vol ? ui::speakerIcon : ui::sunIcon)(g, X(24), cy, ui::dim(vol ? TFT_WHITE : TFT_YELLOW));
      ui::bar(g, X(52), cy - S(8), S(140), S(16), vol ? cfg.volume : cfg.brightness, vol ? VOLUME_MAX : BRIGHTNESS_MAX, vol ? TFT_CYAN : TFT_YELLOW);
      rowBtn(rowLeftBtn, ui::minusIcon, TFT_WHITE).draw(g, top);
      rowBtn(rowRightBtn, ui::plusIcon, TFT_WHITE).draw(g, top);
      break;
    }
    case 4:
      ui::paletteIcon(g, X(24), cy, ui::dim(TFT_WHITE));
      ui::label(g, THEME_NAMES[cfg.theme < THEME_COUNT ? cfg.theme : 0], X(52), cy, middle_left);
      rowBtn(rowRightBtn, ui::nextIcon, TFT_CYAN).draw(g, top);
      break;
    case 5:
      ui::castIcon(g, X(24), cy, ui::dim(ui::rgb(255, 42, 109)));
      ui::label(g, "DLNA", X(52), cy, middle_left);
      ui::toggle(g, X(258), cy - S(15), cfg.dlna, TFT_CYAN);
      break;
    case 6:
      ui::waveIcon(g, X(24), cy, ui::dim(ui::rgb(255, 42, 109)));
      ui::label(g, "Animations", X(52), cy, middle_left);
      ui::toggle(g, X(258), cy - S(15), cfg.animations, TFT_CYAN);
      break;
    case 7:
      ui::minimalIcon(g, X(24), cy, ui::dim(ui::rgb(255, 42, 109)));
      ui::label(g, "Minimal face", X(52), cy, middle_left);
      ui::toggle(g, X(258), cy - S(15), cfg.minimalFace, TFT_CYAN);
      break;
    case 8: {
      ui::lockIcon(g, X(24), cy, ui::dim(certArmedAt ? TFT_RED : TFT_CYAN));
      String label = tlsKey() ? String("TLS ") + String(tlsFingerprint()).substring(0, 8) : String("TLS error");
      if (authPairingPin()[0]) label = String("PIN ") + authPairingPin();
      ui::smallLabel(g, certArmedAt ? "Tap again" : label.c_str(), X(52), cy, middle_left, TFT_CYAN);
      if (tlsKey()) rowBtn(rowLeftBtn, ui::lockIcon, TFT_CYAN).draw(g, top);
      rowBtn(rowRightBtn, ui::retryIcon, (uint16_t)(certArmedAt ? TFT_RED : TFT_LIGHTGREY)).draw(g, top);
      break;
    }
    case 9:
      ui::upIcon(g, X(24), cy, ui::dim(ui::rgb(255, 42, 109)));
      ui::smallLabel(g, fwVersion().c_str(), X(52), cy - S(9), middle_left, TFT_CYAN);
      ui::smallLabel(g, fwHash().c_str(), X(52), cy + S(9), middle_left, TFT_LIGHTGREY);
      break;
    case 10:
      ui::retryIcon(g, X(24), cy, ui::dim(restartArmedAt ? TFT_RED : TFT_WHITE));
      ui::label(g, restartArmedAt ? "Tap again" : "Restart", X(52), cy, middle_left);
      rowBtn(rowRightBtn, ui::retryIcon, (uint16_t)(restartArmedAt ? TFT_RED : TFT_LIGHTGREY)).draw(g, top);
      break;
  }
  if (row < SET_ROWS - 1) g.drawFastHLine(X(8), top + S(SET_ROW) - 1, S(300), ui::dim(TFT_DARKGREY));
}

static void drawSettingsList() {
  int thumb = SET_VIEW * SET_VIEW / (SET_ROWS * SET_ROW);
  int thumbY = SET_HDR + (SET_VIEW - thumb) * setScroll / SET_MAX;
  for (int top = S(SET_HDR); top < lcd.height(); top += face.height()) {
    int h = std::min<int>(face.height(), lcd.height() - top);
    ui::background(face, 0, 0, face.width(), h, top);
    for (int row = 0; row < SET_ROWS; row++) {
      int y = S(SET_HDR + row * SET_ROW - setScroll) - top;
      if (y < h && y + S(SET_ROW) > 0) drawSettingsRow(face, row, y);
    }
    face.fillRect(X(316), S(thumbY) - top, S(3), S(thumb), ui::dim(TFT_CYAN));
    face.pushSprite(0, top);
  }
}

static void drawSettingsHeader() {
  upBtn().draw(lcd);
  downBtn().draw(lcd);
}

static void showSettings() {
  screen = Screen::Settings;
  ui::clearRect(lcd, 0, 0, lcd.width(), S(SET_HDR));
  setBackBtn.draw(lcd);
  drawSettingsHeader();
  lcd.drawFastHLine(0, S(SET_HDR) - 1, lcd.width(), ui::dim(ui::rgb(255, 42, 109)));
  drawSettingsList();
}

static void openSettings() {
  setScroll = 0;
  restartArmedAt = certArmedAt = 0;
  showSettings();
}

static void scrollSettings(int to) {
  to = constrain(to, 0, SET_MAX);
  if (to == setScroll) return;
  bool edge = to == 0 || to == SET_MAX || setScroll == 0 || setScroll == SET_MAX;
  setScroll = to;
  drawSettingsList();
  if (edge) drawSettingsHeader();
}

static const char DAY_LETTERS[] = "MTWTFSS";

static void drawAlarmTime() {
  char buf[8];
  formatAlarm(buf, sizeof buf, editAlarm);
  ui::clearRect(lcd, X(60), S(35), S(200), S(50));
  ui::bigLabel(lcd, buf, X(160), S(60), TFT_YELLOW);
}

static void drawDays() {
  for (int i = 0; i < 7; i++) {
    bool set = editAlarm.days & (1 << i);
    int x = 5 + i * DAY_W;
    lcd.fillRoundRect(X(x), S(DAYS_Y), S(DAY_W - 4), S(DAYS_H), ui::theme().square ? 0 : S(6), set ? ui::dim(ui::theme().accent) : ui::buttonBg());
    char c[2] = {DAY_LETTERS[i], 0};
    ui::smallLabel(lcd, c, X(x + (DAY_W - 4) / 2), S(DAYS_Y + DAYS_H / 2), middle_center, set ? TFT_BLACK : TFT_LIGHTGREY);
  }
}

static void drawAlarmSound() {
  ui::clearRect(lcd, 0, S(162), lcd.width(), S(22));
  ui::smallLabel(lcd, soundName(editAlarm.sound), X(160), S(173), middle_center, TFT_CYAN);
  soundBtn().draw(lcd);
}

static void drawAlarmEdit() {
  screen = Screen::AlarmEdit;
  ui::clear(lcd);
  hourUpBtn.draw(lcd);
  minUpBtn.draw(lcd);
  hourDownBtn.draw(lcd);
  minDownBtn.draw(lcd);
  if (editIndex >= 0) trashBtn().draw(lcd);
  doneBtn.draw(lcd);
  gentleBtn().draw(lcd);
  drawAlarmTime();
  drawDays();
  drawAlarmSound();
}

static void showAlarmEdit(int index) {
  editIndex = index;
  editAlarm = index >= 0 ? alarms.items[index] : AlarmEntry();
  deleteArmed = false;
  drawAlarmEdit();
}

static void drawAlarmRow(int i) {
  const AlarmEntry& a = alarms.items[i];
  int y = i * ROW_H;
  ui::clearRect(lcd, 0, S(y), X(248), S(ROW_H));
  char buf[8];
  formatAlarm(buf, sizeof buf, a);
  ui::label(lcd, buf, X(10), S(y + ROW_H / 2), middle_left);
  if (!a.days) {
    ui::smallLabel(lcd, "once", X(100), S(y + ROW_H / 2), middle_left, TFT_LIGHTGREY);
  } else {
    for (int d = 0; d < 7; d++) {
      char c[2] = {DAY_LETTERS[d], 0};
      ui::smallLabel(lcd, c, X(104 + d * 20), S(y + ROW_H / 2), middle_center, a.days & (1 << d) ? TFT_CYAN : TFT_DARKGREY);
    }
  }
  rowToggleBtn(i).draw(lcd);
}

static void showAlarmList() {
  screen = Screen::AlarmList;
  ui::clear(lcd);
  for (int i = 0; i < alarms.count; i++) drawAlarmRow(i);
  listBackBtn.draw(lcd);
  if (alarms.count < MAX_ALARMS) addAlarmBtn.draw(lcd);
}

static void deleteAlarm(int i) {
  if (i < 0 || i >= alarms.count) return;
  memmove(&alarms.items[i], &alarms.items[i + 1], (alarms.count - i - 1) * sizeof(AlarmEntry));
  alarms.count--;
  saveAlarms(alarms);
  alarmClock.removed(i);
  if (ringingIndex == i) ringingIndex = -1;
  else if (ringingIndex > i) ringingIndex--;
  if (screen == Screen::AlarmEdit) {
    if (editIndex == i) return showAlarmList();
    if (editIndex > i) editIndex--;
  }
}

static bool storeAlarm(int i, const AlarmEntry& a) {
  if (i < 0) {
    if (alarms.count >= MAX_ALARMS) return false;
    i = alarms.count++;
  }
  if (i >= alarms.count) return false;
  alarms.items[i] = a;
  if (!a.on) alarmClock.cancel(i);
  saveAlarms(alarms);
  return true;
}

static void drawRadioTime(time_t t) {
  struct tm now;
  localtime_r(&t, &now);
  if (now.tm_min == lastRadioMinute) return;
  lastRadioMinute = now.tm_min;
  char buf[8];
  strftime(buf, sizeof buf, "%H:%M", &now);
  ui::clearRect(lcd, 0, 0, lcd.width(), S(40));
  ui::label(lcd, buf, X(160), S(20));
}

static void drawStation() {
  const Station* s = station(cfg.radioIndex);
  String name = castOn ? (castTitle.isEmpty() ? String("Cast") : castTitle) : s ? String(s->name) : String("-");
  if (name.length() > 24) name = name.substring(0, 23) + "~";
  ui::clearRect(lcd, 0, S(44), lcd.width(), S(60));
  if (castOn) ui::smallLabel(lcd, (String(appCastSource()) + (castPaused ? " - paused" : "")).c_str(), X(160), S(54), middle_center, ui::theme().accent);
  ui::label(lcd, name.c_str(), X(160), S(castOn ? 80 : 74));
}

static void showRadio() {
  screen = Screen::Radio;
  lastRadioMinute = -1;
  ui::clear(lcd);
  drawRadioTime(time(nullptr));
  drawStation();
  prevBtn.draw(lcd);
  playBtn().draw(lcd);
  nextBtn.draw(lcd);
  radioCloseBtn.draw(lcd);
}

static void playRadio() {
  voiceStart = 0;
  voiceResumeRadio = false;
  dropCast();
  const Station* s = station(cfg.radioIndex);
  radioOn = s != nullptr;
  if (s) {
    audioPlay(s->url);
    hookEvent("radio_started", s->name);
  } else {
    audioStop();
  }
}

static void radioHalted(const char* why) {
  if (radioOn) hookEvent("radio_stopped", why);
  radioOn = false;
}

static void stopRadio() {
  voiceStart = 0;
  voiceResumeRadio = false;
  dropCast();
  radioHalted("stopped");
  audioStop();
}

static void changeStation(int delta) {
  if (stations.count == 0) return;
  cfg.radioIndex = (cfg.radioIndex + stations.count + delta) % stations.count;
  saveConfig(cfg);
  if (screen == Screen::Radio) drawStation();
  if (radioOn) playRadio();
}

static void drawSunrise(uint32_t ms) {
  const ui::Theme& th = ui::theme();
  const int HZ = S(100), R = S(34);
  int p = std::min(ms, FADE_MS) * 100 / FADE_MS;
  uint16_t glow = th.decor ? th.sunBottom : th.accent;
  for (int y = 0; y < HZ; y += S(4)) {
    uint16_t base = th.bandCount > 1 ? ui::lerp(th.bands[0], th.bands[th.bandCount - 1], y, HZ) : th.bands[0];
    face.fillRect(0, y, face.width(), S(4), ui::scale(ui::lerp(ui::lerp(0, base, 30 + 70 * p / 100, 100), glow, y * p * 6, HZ * 1000)));
  }
  int cy = HZ + R - R * p / 100;
  uint16_t top = th.decor ? th.sunTop : th.accent;
  for (int y = std::max(cy - R, 0); y < std::min(cy + R + 1, HZ); y++) {
    int f = y - (cy - R);
    if (th.decor && f * 100 / R > 55 && f % S(5) < S(2)) continue;
    int dx = sqrtf(R * R - (y - cy) * (y - cy));
    face.drawFastHLine(X(160) - dx, y, 2 * dx + 1, ui::scale(ui::lerp(top, glow, f, 2 * R)));
  }
  ui::grid(face, HZ, face.height());
  if (th.amber)
    for (int y = 0; y < face.height(); y += S(3)) face.drawFastHLine(0, y, face.width(), TFT_BLACK);
  ui::font(face, &fonts::Font7);
  face.setTextDatum(middle_center);
  glowText(face, ringLabel, X(160), S(40), th.ringGlow, 2);
  face.setTextColor(ui::scale(th.ringDigits));
  face.drawString(ringLabel, X(160), S(40));
  face.pushSprite(0, 0);
}

static void drawRinging() {
  const ui::Theme& th = ui::theme();
  if (ringGentle) {
    lcd.fillRect(0, face.height(), lcd.width(), lcd.height() - face.height(), ui::scale(th.ringBg));
    drawSunrise(millis() - ringMs);
  } else {
    lcd.fillScreen(ui::scale(th.ringBg));
    ui::bellIcon(lcd, X(160), S(24), ui::scale(th.ringDigits));
    ui::font(lcd, &fonts::Font7);
    lcd.setTextDatum(middle_center);
    glowText(lcd, ringLabel, X(160), S(88), th.ringGlow, 2);
    lcd.setTextColor(ui::scale(th.ringDigits));
    lcd.drawString(ringLabel, X(160), S(88));
  }
  int r = th.square ? 0 : S(10);
  for (auto b : {std::make_pair(&snoozeBtn, std::make_pair(th.snoozeFill, th.snoozeIcon)),
                 std::make_pair(&stopBtn, std::make_pair(th.stopFill, th.stopIcon))}) {
    lcd.fillRoundRect(X(b.first->x), S(b.first->y), S(b.first->w), S(b.first->h), r, ui::scale(b.second.first));
    b.first->icon(lcd, X(b.first->x) + S(b.first->w) / 2, S(b.first->y) + S(b.first->h) / 2, ui::scale(b.second.second));
  }
}

static void startRinging(time_t now, int index) {
  if (timerState == TimerState::Ringing) timerState = TimerState::Off;
  screen = Screen::Ringing;
  ringingIndex = index;
  int8_t sound = SOUND_BEEP;
  bool gentle = false;
  if (index >= 0 && index < alarms.count) {
    sound = alarms.items[index].sound;
    gentle = alarms.items[index].gentle;
    if (!alarms.items[index].days && alarms.items[index].on) {
      alarms.items[index].on = false;
      saveAlarms(alarms);
    }
  }
  ringStart = now;
  ringGentle = gentle && cfg.volume > 1;
  ringMs = ringDrawn = millis();
  radioHalted("alarm");
  previewUntil = 0;
  voiceStart = 0;
  voiceResumeRadio = false;
  audioSetVolume(ringGentle ? 1 : cfg.volume, VOLUME_MAX);
  ringStreamed = startSound(sound);
  lastHeard = millis();
  struct tm t;
  localtime_r(&now, &t);
  strftime(ringLabel, sizeof ringLabel, "%H:%M", &t);
  hookEvent("alarm_ringing", ringLabel);
  drawRinging();
}

static void fadeTick() {
  uint32_t ms = millis() - ringMs;
  if (ms >= FADE_MS) {
    ringGentle = false;
    audioSetVolume(cfg.volume, VOLUME_MAX);
    return drawRinging();
  }
  if (millis() - ringDrawn < 1000) return;
  ringDrawn = millis();
  audioSetVolume(1 + (cfg.volume - 1) * ms / FADE_MS, VOLUME_MAX);
  drawSunrise(ms);
}

static void endRinging(const char* event, const char* detail = "") {
  hookEvent(event, detail);
  audioStop();
  ringGentle = false;
  audioSetVolume(cfg.volume, VOLUME_MAX);
  showClock();
}

static void ring() {
  if (time(nullptr) - ringStart > RING_SECONDS) return endRinging("alarm_stopped", "timeout");
  if (ringGentle) fadeTick();
  if (!ringStreamed) return;
  if (audioPlaying()) lastHeard = millis();
  else if (millis() - lastHeard > STREAM_GRACE_MS) {
    Serial.println("alarm sound silent, falling back to beep");
    ringStreamed = false;
    audioSynth(Synth::Beep);
  }
}

static const uint32_t FRAME_MS = 83;
static struct tm faceTime;
static bool faceAnimated;
static uint32_t lastFrame, frameUs, loopMs, loopMax, loopMark;
static int scanPrev = -1;

static bool animating() { return cfg.animations && screen == Screen::Clock && cfg.brightness > 1; }

static int timeY() { return iconsHidden() ? 66 : 44; }

static void renderFace(const struct tm& now, uint32_t t, bool anim) {
  const ui::Theme& th = ui::theme();
  char buf[32];
  int cx = face.width() / 2;
  uint32_t t4 = t % 4000;
  ui::background(face, 0, 0, face.width(), face.height(), S(FACE_Y));
  int bob = anim && th.chrome ? (int)lroundf(S(3) * sinf(t * 6.2832f / 4000)) : 0;
  ui::sun(face, cx, face.height() + bob, S(60), anim && !th.chrome ? (t / 20) % 300 : 0);
  face.setTextDatum(middle_center);
  int ty = S(timeY());

  strftime(buf, sizeof buf, "%H:%M:%S", &now);
  ui::font(face, &fonts::Font7);
  int glitch = anim && th.amber && t4 >= 2490 && t4 < 2656 ? (t4 < 2573 ? S(5) : S(-4)) : 0;
  int tx = cx + glitch;
  if (th.chrome) {
    glowText(face, buf, tx, ty, th.glow, -2);
  } else if (th.amber) {
    glowText(face, buf, tx, ty, th.glow, -1);
  } else {
    int pulse = anim ? 60 + (int)(40 * (0.5f + 0.5f * sinf(t * 6.2832f / 3000))) : 100;
    glowText(face, buf, tx, ty, ui::lerp(0, th.glow, pulse, 100), 3);
  }
  uint16_t core = ui::scale(th.amber ? th.accent : 0xFFFF);
  face.setTextColor(core);
  face.drawString(buf, tx, ty);
  int tw = face.textWidth(buf);
  if (th.chrome) {
    int shine = anim && t4 >= 2200 && t4 < 3400 ? S(-20) + (int)((t4 - 2200) * (tw + S(60)) / 1200) : -1000;
    chromeDigits(face, cx - tw / 2, ty - S(24), tw, S(48), core, shine == -1000 ? -1000 : cx - tw / 2 + shine);
  }
  if (anim && th.amber && (t / 500) % 2 == 0) face.fillRect(cx + tw / 2 + S(4), ty - S(22), S(8), S(44), core);

  bool wx = weatherNow().valid;
  strftime(buf, sizeof buf, wx ? "%a %d %b" : "%a %d %b %Y", &now);
  ui::font(face, &fonts::FreeSans12pt7b);
  face.setTextColor(ui::dim(th.text));
  if (iconsHidden()) {
  } else if (wx) {
    face.setTextDatum(middle_left);
    face.drawString(buf, X(8), S(114));
    drawWeather(face, S(114));
  } else {
    face.drawString(buf, cx, S(114));
  }
  if (th.amber) {
    for (int y = 0; y < face.height(); y += S(3)) face.drawFastHLine(0, y, face.width(), TFT_BLACK);
    if (anim) face.drawFastHLine(0, t4 * face.height() / 4000, face.width(), ui::scale(ui::lerp(0, th.accent, 4, 10)));
    ui::stripe(face, S(1));
  }
}

static void pushFaceRect(int x, int y, int w, int h) {
  lcd.setClipRect(x, S(FACE_Y) + y, w, h);
  face.pushSprite(0, S(FACE_Y));
  lcd.clearClipRect();
}

static void drawClock(const struct tm& now) {
  faceTime = now;
  renderFace(now, millis(), animating());
  face.pushSprite(0, S(FACE_Y));
}

static void animTick() {
  bool on = animating();
  if (!on) {
    if (faceAnimated && screen == Screen::Clock) {
      faceAnimated = false;
      lastDrawn = 0;
      floorPhase = 0;
      drawFloor();
    }
    faceAnimated = false;
    return;
  }
  uint32_t now = millis();
  if (now - lastFrame < FRAME_MS || lastDrawn == 0) return;
  lastFrame = now;
  faceAnimated = true;
  uint32_t start = micros();
  const ui::Theme& th = ui::theme();
  uint32_t t4 = now % 4000;
  renderFace(faceTime, now, true);
  if (th.chrome) {
    pushFaceRect(X(98), S(74), S(124), S(66));
    if (t4 >= 2200 && t4 < 3400 + FRAME_MS) pushFaceRect(0, S(timeY() - 26), board::WIDTH, S(52));
  } else if (th.amber) {
    pushFaceRect(0, S(timeY() - 34), board::WIDTH, S(64));
    int y = t4 * face.height() / 4000, top = scanPrev < 0 || scanPrev > y ? y : scanPrev;
    pushFaceRect(0, top, board::WIDTH, y - top + 1);
    if (scanPrev > y) pushFaceRect(0, scanPrev, board::WIDTH, 1);
    scanPrev = y;
  } else {
    pushFaceRect(X(16), S(timeY() - 36), S(288), S(72));
    pushFaceRect(X(98), S(78), S(124), S(62));
    floorPhase = (now % 1000) / 1000.0f;
    drawFloor();
  }
  frameUs = (frameUs * 7 + (micros() - start)) / 8;
}

static uint32_t timerRemaining() {
  if (timerState == TimerState::Paused) return timerLeft;
  if (timerState != TimerState::Running) return 0;
  int32_t left = kitchenEnd - millis();
  return left > 0 ? left : 0;
}

static void formatTimer(char* buf, size_t n) {
  uint32_t s = (timerRemaining() + 999) / 1000;
  snprintf(buf, n, "%02lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
}

static void floorOverlays(lgfx::LovyanGFX& g, int dy) {
  if (iconsHidden()) return;
  if (nextAlarmText[0]) {
    if (ui::theme().decor) g.fillRoundRect(X(96), S(205 + dy), S(128), S(28), S(6), ui::scale(ui::lerp(0, ui::theme().bands[0], 9, 10)));
    ui::bellIcon(g, X(114), S(218 + dy), ui::dim(TFT_YELLOW));
    ui::label(g, nextAlarmText, X(134), S(218 + dy), middle_left);
  }
  if (voiceFailUntil) {
    ui::voiceFailIcon(g, X(22), S(218 + dy));
  } else if (timerState == TimerState::Running || timerState == TimerState::Paused) {
    char buf[8];
    formatTimer(buf, sizeof buf);
    uint16_t c = timerState == TimerState::Paused ? TFT_DARKGREY : TFT_YELLOW;
    ui::hourglassIcon(g, X(12), S(218 + dy), ui::dim(c));
    ui::smallLabel(g, buf, X(26), S(218 + dy), middle_left, c);
  }
}

static void drawTimerBadge() {
  bool on = timerState == TimerState::Running || timerState == TimerState::Paused;
  if (!on && !timerBadge) return;
  timerBadge = on;
  drawFloor();
}

static void tickClock(time_t t) {
  if (t == lastDrawn) return;
  lastDrawn = t;
  struct tm now;
  localtime_r(&t, &now);
  drawClock(now);
  if (iconsHidden()) drawTopRow(false);
  if (now.tm_min != lastNextMinute) {
    lastNextMinute = now.tm_min;
    drawNextAlarm(t);
  }
  drawTimerBadge();
}

static bool presetRect(int i, int& x, int& y, int& w) {
  x = 10 + (i % 4) * 76;
  y = 50 + (i / 4) * 66;
  w = i == 6 ? 148 : 72;
  return i <= 6;
}

static void drawTimerDigits(bool force) {
  uint32_t s = (timerRemaining() + 999) / 1000;
  if (!force && s == timerShown) return;
  timerShown = s;
  char buf[8];
  formatTimer(buf, sizeof buf);
  ui::clearRect(lcd, 0, S(30), lcd.width(), S(72));
  ui::bigLabel(lcd, buf, X(160), S(66), timerState == TimerState::Paused ? TFT_DARKGREY : TFT_YELLOW);
}

static void showTimer() {
  screen = Screen::Timer;
  ui::clear(lcd);
  if (timerState == TimerState::Off) {
    ui::hourglassIcon(lcd, X(160), S(24), ui::dim(TFT_YELLOW));
    int bx, by, bw;
    for (int i = 0; presetRect(i, bx, by, bw); i++) {
      if (i < 6) ui::textButton(lcd, bx, by, bw, 58, TIMER_LABELS[i], TFT_CYAN);
      else ui::Button{(int16_t)bx, (int16_t)by, (int16_t)bw, 58, ui::pencilIcon, TFT_YELLOW}.draw(lcd);
    }
    ui::textButton(lcd, timerSoundBtn.x, timerSoundBtn.y, timerSoundBtn.w, timerSoundBtn.h, TIMER_SOUNDS[cfg.timerSound], TFT_YELLOW);
  } else {
    ui::hourglassIcon(lcd, X(160), S(16), ui::dim(TFT_YELLOW));
    timerMinusBtn.draw(lcd);
    timerPauseBtn().draw(lcd);
    timerPlusBtn.draw(lcd);
    timerCancelBtn.draw(lcd);
    drawTimerDigits(true);
  }
  timerBackBtn.draw(lcd);
}

static void timerStart(uint32_t seconds) {
  timerState = TimerState::Running;
  kitchenEnd = millis() + seconds * 1000;
}

static void drawCustomTime() {
  char buf[8];
  snprintf(buf, sizeof buf, "%02lu:%02lu", (unsigned long)(customSec / 60), (unsigned long)(customSec % 60));
  ui::clearRect(lcd, X(60), S(35), S(200), S(50));
  ui::bigLabel(lcd, buf, X(160), S(60), TFT_YELLOW);
}

static void showTimerSet() {
  screen = Screen::TimerSet;
  ui::clear(lcd);
  hourUpBtn.draw(lcd);
  minUpBtn.draw(lcd);
  hourDownBtn.draw(lcd);
  minDownBtn.draw(lcd);
  timerBackBtn.draw(lcd);
  timerStartBtn.draw(lcd);
  drawCustomTime();
}

static void timerSetPaused(bool pause) {
  if (pause && timerState == TimerState::Running) {
    timerLeft = timerRemaining();
    timerState = TimerState::Paused;
  } else if (!pause && timerState == TimerState::Paused) {
    kitchenEnd = millis() + timerLeft;
    timerState = TimerState::Running;
  }
}

static void timerAdjust(int32_t ms) {
  uint32_t left = constrain((int32_t)timerRemaining() + ms, 1000, (int32_t)TIMER_MAX_MS);
  if (timerState == TimerState::Running) kitchenEnd = millis() + left;
  else if (timerState == TimerState::Paused) timerLeft = left;
}

static void drawTimerRing() {
  const ui::Theme& th = ui::theme();
  lcd.fillScreen(ui::scale(th.ringBg));
  ui::hourglassIcon(lcd, X(160), S(30), ui::scale(th.ringDigits));
  ui::font(lcd, &fonts::Font7);
  lcd.setTextDatum(middle_center);
  glowText(lcd, "00:00", X(160), S(88), th.ringGlow, 2);
  lcd.setTextColor(ui::scale(th.ringDigits));
  lcd.drawString("00:00", X(160), S(88));
  lcd.fillRoundRect(X(timerStopBtn.x), S(timerStopBtn.y), S(timerStopBtn.w), S(timerStopBtn.h), th.square ? 0 : S(10), ui::scale(th.stopFill));
  ui::closeIcon(lcd, X(160), S(185), ui::scale(th.stopIcon));
}

static void startTimerRing() {
  timerState = TimerState::Ringing;
  timerRingStart = millis();
  screen = Screen::TimerRing;
  radioHalted("timer");
  hookEvent("timer_done");
  previewUntil = 0;
  voiceStart = 0;
  voiceResumeRadio = false;
  dropCast();
  audioSetVolume(cfg.volume, VOLUME_MAX);
  audioSynth((Synth)cfg.timerSound);
  drawTimerRing();
}

static void stopTimerRing() {
  timerState = TimerState::Off;
  audioStop();
  showClock();
}

static bool anyRinging() { return screen == Screen::Ringing || screen == Screen::TimerRing; }

static void step(uint8_t& v, int delta, int lo, int hi) { v = v + delta < lo ? hi : v + delta > hi ? lo : v + delta; }

static void changeVolume(int delta) {
  cfg.volume = constrain(cfg.volume + delta, 1, VOLUME_MAX);
  saveConfig(cfg);
  audioSetVolume(cfg.volume, VOLUME_MAX);
  drawSettingsList();
  if (!radioOn) audioTone(1000, 120);
}

static void changeBrightness(int delta) {
  cfg.brightness = constrain(cfg.brightness + delta, 1, BRIGHTNESS_MAX);
  saveConfig(cfg);
  setBrightness(cfg.brightness);
  showSettings();
}

static void handleRepeatable(int x, int y) {
  if (screen == Screen::TimerSet) {
    int m = customSec / 60, s = customSec % 60 / 5 * 5;
    if (hourUpBtn.hit(x, y)) m = m >= 99 ? 0 : m + 1;
    else if (hourDownBtn.hit(x, y)) m = m <= 0 ? 99 : m - 1;
    else if (minUpBtn.hit(x, y)) s = s >= 55 ? 0 : s + 5;
    else if (minDownBtn.hit(x, y)) s = s <= 0 ? 55 : s - 5;
    else return;
    customSec = m * 60 + s;
    return drawCustomTime();
  }
  if (hourUpBtn.hit(x, y)) step(editAlarm.hour, 1, 0, 23);
  else if (hourDownBtn.hit(x, y)) step(editAlarm.hour, -1, 0, 23);
  else if (minUpBtn.hit(x, y)) step(editAlarm.minute, 1, 0, 59);
  else if (minDownBtn.hit(x, y)) step(editAlarm.minute, -1, 0, 59);
  else return;
  drawAlarmTime();
}

static void settingsTap(int x, int y) {
  if (y < SET_HDR) {
    if (setBackBtn.hit(x, y)) showClock();
    else if (upBtn().hit(x, y)) scrollSettings(setScroll - SET_ROW);
    else if (downBtn().hit(x, y)) scrollSettings(setScroll + SET_ROW);
    return;
  }
  int cy = y - SET_HDR + setScroll, row = cy / SET_ROW, ry = cy % SET_ROW;
  bool left = rowLeftBtn.hit(x, ry), right = rowRightBtn.hit(x, ry);
  switch (row) {
    case 0:
      if (right) setupFlow(true);
      break;
    case 1:
      if (right && !pinIsDefault()) {
        authReset();
        pinFlashUntil = millis() + 1500;
        drawSettingsList();
      }
      break;
    case 2:
      if (left || right) changeVolume(right ? 1 : -1);
      break;
    case 3:
      if (left || right) changeBrightness(right ? 1 : -1);
      break;
    case 4:
      if (right) appSetTheme(cfg.theme >= 2 ? 0 : cfg.theme + 1);
      break;
    case 5:
      if (x >= 250) appSetDlna(!cfg.dlna);
      break;
    case 6:
      if (x >= 250) appSetAnimations(!cfg.animations);
      break;
    case 7:
      if (x >= 250) appSetMinimalFace(!cfg.minimalFace);
      break;
    case 8:
      if (WiFi.status() != WL_CONNECTED) break;
      if (left && tlsKey()) {
        certArmedAt = 0;
        authStartPairing();
        drawSettingsList();
        break;
      }
      if (!right) break;
      if (certArmedAt) {
        certArmedAt = 0;
        if (!httpsStop()) break;
        if (!tlsRegenerate(cfg.name)) Serial.println("Certificate replacement failed");
        httpsBegin();
      } else {
        certArmedAt = millis();
      }
      drawSettingsList();
      break;
    case 10:
      if (!right) break;
      if (restartArmedAt) {
        appReboot(0);
      } else {
        restartArmedAt = millis() | 1;
        drawSettingsList();
      }
      break;
  }
}

static void handleTap(int x, int y) {
  switch (screen) {
    case Screen::Clock:
      if (gearBtn.hit(x, y)) openSettings();
      else if (bellBtn().hit(x, y)) showAlarmList();
      else if (radioBtn().hit(x, y)) showRadio();
      else if (timerBtn().hit(x, y)) showTimer();
      break;
    case Screen::Timer:
      if (timerBackBtn.hit(x, y)) {
        stopPreview();
        return showClock();
      }
      if (timerState == TimerState::Off) {
        int bx, by, bw;
        for (int i = 0; presetRect(i, bx, by, bw); i++) {
          if (x < bx || x >= bx + bw || y < by || y >= by + 58) continue;
          stopPreview();
          if (i == 6) return showTimerSet();
          timerStart(TIMER_PRESETS[i] * 60);
          return showTimer();
        }
        if (timerSoundBtn.hit(x, y)) {
          appTimer("sound", (cfg.timerSound + 1) % TIMER_SOUND_COUNT);
          appTimer("preview", cfg.timerSound);
        }
      } else if (timerCancelBtn.hit(x, y)) {
        timerState = TimerState::Off;
        showTimer();
      } else if (timerPauseBtn().hit(x, y)) {
        timerSetPaused(timerState == TimerState::Running);
        timerPauseBtn().draw(lcd);
        drawTimerDigits(true);
      } else if (timerMinusBtn.hit(x, y) || timerPlusBtn.hit(x, y)) {
        timerAdjust(timerPlusBtn.hit(x, y) ? 60000 : -60000);
        drawTimerDigits(true);
      }
      break;
    case Screen::TimerSet:
      if (timerBackBtn.hit(x, y)) showTimer();
      else if (timerStartBtn.hit(x, y)) {
        customSec = std::max(customSec, TIMER_MIN_S);
        timerStart(customSec);
        showTimer();
      } else {
        handleRepeatable(x, y);
      }
      break;
    case Screen::TimerRing:
      if (timerStopBtn.hit(x, y)) stopTimerRing();
      break;
    case Screen::Settings:
      settingsTap(x, y);
      break;
    case Screen::AlarmList:
      if (listBackBtn.hit(x, y)) {
        showClock();
      } else if (alarms.count < MAX_ALARMS && addAlarmBtn.hit(x, y)) {
        showAlarmEdit(-1);
      } else if (y < alarms.count * ROW_H) {
        int i = y / ROW_H;
        if (rowToggleBtn(i).hit(x, y)) {
          alarms.items[i].on = !alarms.items[i].on;
          if (!alarms.items[i].on) alarmClock.cancel(i);
          saveAlarms(alarms);
          drawAlarmRow(i);
        } else {
          showAlarmEdit(i);
        }
      }
      break;
    case Screen::AlarmEdit:
      if (y >= DAYS_Y && y < DAYS_Y + DAYS_H) {
        editAlarm.days ^= 1 << constrain((x - 5) / DAY_W, 0, 6);
        drawDays();
      } else if (gentleBtn().hit(x, y)) {
        editAlarm.gentle = !editAlarm.gentle;
        gentleBtn().draw(lcd);
      } else if (soundBtn().hit(x, y)) {
        editAlarm.sound = nextSound(editAlarm.sound);
        drawAlarmSound();
        radioHalted("preview");
        startSound(editAlarm.sound);
        previewUntil = millis() + PREVIEW_MS;
      } else if (editIndex >= 0 && trashBtn().hit(x, y)) {
        if (!deleteArmed) {
          deleteArmed = true;
          trashBtn().draw(lcd);
        } else {
          stopPreview();
          deleteAlarm(editIndex);
          showAlarmList();
        }
      } else if (doneBtn.hit(x, y)) {
        stopPreview();
        editAlarm.on = true;
        storeAlarm(editIndex, editAlarm);
        showAlarmList();
      } else {
        handleRepeatable(x, y);
      }
      break;
    case Screen::Ringing:
      if (snoozeBtn.hit(x, y)) {
        alarmClock.snooze(ringingIndex, time(nullptr));
        endRinging("alarm_snoozed", "device");
      } else if (stopBtn.hit(x, y)) {
        alarmClock.cancel();
        endRinging("alarm_stopped", "device");
      }
      break;
    case Screen::Radio:
      if (prevBtn.hit(x, y)) changeStation(-1);
      else if (nextBtn.hit(x, y)) changeStation(1);
      else if (playBtn().hit(x, y)) {
        radioOn || castOn ? stopRadio() : playRadio();
        showRadio();
      } else if (radioCloseBtn.hit(x, y)) {
        showClock();
      }
      break;
    case Screen::Error:
      if (retryBtn.hit(x, y)) connectStored();
      else if (setupBtn.hit(x, y)) setupFlow(false);
      break;
  }
}

extern "C" bool verifyRollbackLater() { return true; }

static void markFirmwareValid() {
  esp_ota_img_states_t st;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
    esp_ota_mark_app_valid_cancel_rollback();
}

static void confirmFirmware() {
#ifdef OTA_ROLLBACK_TEST
  if (millis() > 40000) ESP.restart();
  return;
#endif
  static bool done;
  if (done || millis() < 30000 || WiFi.status() != WL_CONNECTED) return;
  done = true;
  markFirmwareValid();
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.printf("reset reason %d\n", (int)esp_reset_reason());
  loadConfig(cfg);
  loadAlarms(alarms, cfg);
  soundsBegin();
  loadStations(stations);
  hookBegin();
  ui::brightness() = cfg.brightness;
  ui::themeIndex() = cfg.theme;
  lcd.init();
  setBrightness(cfg.brightness);
  lcd.setRotation(board::ROTATION);
  face.setPsram(true);
  if (!face.createSprite(lcd.width(), S(140))) Serial.println("face sprite alloc failed");
  floorStrip.setPsram(true);
  floorStrip.createSprite(lcd.width(), S(40));
  if (board::PANEL_READBACK) printControllerId();
  ui::clear(lcd);
  if (audioBegin()) audioSetVolume(cfg.volume, VOLUME_MAX);
  micBegin();
  connectStored();
}

void loop() {
  int x, y;
  uint32_t loopNow = millis();
  if (loopMark) loopMax = std::max(loopMax, loopNow - loopMark);
  loopMark = loopNow;
  static uint32_t loopWindow;
  if (loopNow - loopWindow > 5000) {
    loopMs = loopMax;
    loopMax = 0;
    loopWindow = loopNow;
  }
  Touch ev = touchPoll(lcd, x, y);
  bool settingsPress = pressScreen == Screen::Settings && screen == Screen::Settings;
  if (ev == Touch::Tap) {
    pressScreen = screen;
    if (screen == Screen::Clock && iconsHidden()) {
      setIcons(true);
      pressScreen = Screen::Error;
    } else if (screen == Screen::Settings) {
      pressX = x;
      pressY = y;
      pressScroll = setScroll;
      dragging = false;
    } else {
      handleTap(x, y);
    }
  } else if ((ev == Touch::Move || ev == Touch::Repeat) && settingsPress && pressY >= SET_HDR) {
    if (dragging || abs(y - pressY) >= DRAG_DEADZONE) {
      dragging = true;
      scrollSettings(pressScroll - (y - pressY));
    }
  } else if (ev == Touch::Release && settingsPress) {
    if (!dragging) handleTap(pressX, pressY);
  } else if (ev == Touch::Repeat && screen == pressScreen && (screen == Screen::AlarmEdit || screen == Screen::TimerSet)) {
    handleRepeatable(x, y);
  }

  if (ev != Touch::None && screen == Screen::Clock && iconsShown) iconsUntil = millis() + ICONS_MS;
  if (iconsShown && cfg.minimalFace && (int32_t)(millis() - iconsUntil) > 0) setIcons(false);
  time_t t = time(nullptr);
  if (t >= TIME_VALID) {
    int due = alarmClock.due(alarms, t);
    if (due >= 0) startRinging(t, due);
  }
  if (timerState == TimerState::Running && timerRemaining() == 0 && !anyRinging()) startTimerRing();
  if (screen == Screen::TimerRing && millis() - timerRingStart > TIMER_RING_MS) stopTimerRing();
  if (screen == Screen::Timer && timerState != TimerState::Off) drawTimerDigits(false);

  if (authExpirePairing()) appPinChanged();
  webLoop();
  if (castOn && !castPaused) {
    uint32_t ms = millis();
    if (ms - castStart > 800 && audioRunning()) {
      castLastHeard = ms;
      if (!castHeard && audioPlaying()) {
        castHeard = true;
        if (screen == Screen::Radio) drawStation();
      }
    }
    uint32_t pos, dur;
    audioPosition(pos, dur);
    uint32_t endGrace = dur == 0 ? CAST_LIVE_MS : pos + 1 < dur ? CAST_MIDFILE_MS : CAST_END_MS;
    if ((castHeard && ms - castLastHeard > endGrace) || (!castHeard && ms - castStart > CAST_START_MS)) {
      Serial.printf("cast %s\n", castHeard ? "ended" : "failed to start");
      dropCast();
      audioStop();
      if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
    }
  }
  if (screen == Screen::Ringing) ring();
  if (screen == Screen::Clock && t >= TIME_VALID) tickClock(t);
  if (screen == Screen::Radio) drawRadioTime(t);
  if (previewUntil && millis() > previewUntil) stopPreview();
  if (voiceStart && audioPlaying() && millis() - voiceStart > 800) voiceHeard = true;
  if (voiceStart && millis() - voiceStart > 1500 && (audioIdle() || millis() - voiceStart > VOICE_MAX_MS)) {
    voiceStart = 0;
    if (!voiceHeard) appVoiceStatus("Could not decode this file");
    else voiceStatus = "Played";
    audioStop();
    if (voiceResumeRadio) playRadio();
    else if (voiceResumeCast) appCastPlay(castUrl.c_str(), castTitle.c_str(), castDlna);
    voiceResumeRadio = false;
    voiceResumeCast = false;
    if (screen == Screen::Clock) showClock();
  }
  if (voiceFailUntil && millis() > voiceFailUntil) {
    voiceFailUntil = 0;
    if (screen == Screen::Clock) showClock();
  }
  if (pinFlashUntil && millis() > pinFlashUntil) {
    pinFlashUntil = 0;
    if (screen == Screen::Settings) showSettings();
  }
  confirmFirmware();
  rebootTick();
  hookLoop(screen != Screen::Updating);
  weatherLoop(!anyRinging() && screen != Screen::Updating);
  if (weatherTake()) lastDrawn = 0;
  uint32_t until = millis() + 50;
  do {
    animTick();
    webLoop();
    delay(2);
  } while ((int32_t)(until - millis()) > 0);
}

static void refreshScreen() {
  switch (screen) {
    case Screen::Clock: return showClock();
    case Screen::Settings: return showSettings();
    case Screen::AlarmList: return showAlarmList();
    case Screen::AlarmEdit: return drawAlarmEdit();
    case Screen::Radio: return showRadio();
    case Screen::Timer: return showTimer();
    case Screen::TimerSet: return showTimerSet();
    case Screen::TimerRing: return drawTimerRing();
    default: return;
  }
}

const Config& appConfig() { return cfg; }
const StationList& appStations() { return stations; }
bool appRadioOn() { return radioOn; }
bool appRinging() { return screen == Screen::Ringing; }
const char* appSoundName(int8_t sound) { return soundName(sound); }

const AlarmList& appAlarms() { return alarms; }

bool appSaveAlarm(int index, const AlarmEntry& a) {
  if (!storeAlarm(index, a)) return false;
  if (screen != Screen::AlarmEdit) refreshScreen();
  return true;
}

bool appDeleteAlarm(int index) {
  if (index < 0 || index >= alarms.count) return false;
  deleteAlarm(index);
  if (screen != Screen::AlarmEdit) refreshScreen();
  return true;
}

void appPreview(int8_t sound) {
  if (anyRinging()) return;
  radioHalted("preview");
  startSound(sound);
  previewUntil = millis() + PREVIEW_MS;
  if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
}

void appSetVolume(uint8_t level) {
  cfg.volume = level;
  saveConfig(cfg);
  audioSetVolume(cfg.volume, VOLUME_MAX);
  if (screen == Screen::Settings) showSettings();
}

void appSetBrightness(uint8_t level) {
  cfg.brightness = level;
  saveConfig(cfg);
  setBrightness(cfg.brightness);
  refreshScreen();
}

void appRadioPlay(bool on) {
  if (anyRinging()) return;
  previewUntil = 0;
  on ? playRadio() : stopRadio();
  if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
}

void appRadioStep(int delta) {
  changeStation(delta);
}

void appRing(bool snooze) {
  if (screen != Screen::Ringing) return;
  snooze ? alarmClock.snooze(ringingIndex, time(nullptr)) : alarmClock.cancel();
  endRinging(snooze ? "alarm_snoozed" : "alarm_stopped", "remote");
}

bool appAddStation(const char* name, const char* url) {
  bool added = addStation(stations, name, url);
  if (added && screen == Screen::AlarmEdit) drawAlarmSound();
  if (added && screen == Screen::Radio) drawStation();
  return added;
}

void appRemoveStation(int index) {
  removeStation(stations, index);
  stationRemoved(index);
}

bool appMoveStation(int from, int to) {
  if (from < 0 || from >= stations.count || to < 0 || to >= stations.count) return false;
  if (from == to) return true;
  if (!moveStation(stations, from, to)) return false;
  stationMoved(from, to);
  return true;
}

void appSoundChanged() {
  if (screen == Screen::AlarmEdit) drawAlarmSound();
}

void appPinChanged() {
  if (screen == Screen::Settings) showSettings();
}

void appPlayVoice(const char* path) {
  if (anyRinging()) return appVoiceStatus("Alarm is ringing");
  previewUntil = 0;
  if (!voiceStart) {
    voiceResumeRadio = radioOn;
    voiceResumeCast = castOn && !castPaused;
  }
  radioHalted("voice");
  castOn = false;
  voiceStart = millis();
  voiceHeard = false;
  voiceStatus = "Playing";
  audioPlayFile(path, false);
  if (screen == Screen::Clock) ui::speakerIcon(lcd, X(30), S(218), ui::dim(TFT_GREEN));
}

const char* appVoiceStatus() { return voiceStatus.c_str(); }

void appVoiceStatus(const char* status) {
  voiceStatus = status;
  Serial.printf("voice: %s\n", status);
  voiceFailUntil = millis() + 4000;
  if (screen == Screen::Clock) drawFloor();
}

void appSetTheme(uint8_t theme) {
  cfg.theme = theme;
  saveConfig(cfg);
  ui::themeIndex() = theme;
  refreshScreen();
}

void appSetPlace(float lat, float lon, const char* name) {
  cfg.lat = lat;
  cfg.lon = lon;
  strlcpy(cfg.place, name, sizeof cfg.place);
  saveConfig(cfg);
  weatherRefresh();
  lastDrawn = 0;
}

void appSetUnits(uint8_t fahrenheit) {
  cfg.fahrenheit = fahrenheit;
  saveConfig(cfg);
  lastDrawn = 0;
}

bool appTimer(const String& action, long value) {
  if (action == "start" && value >= TIMER_MIN_S && value <= TIMER_MAX_S && timerState != TimerState::Ringing) timerStart(value);
  else if (action == "pause" || action == "resume") timerSetPaused(action == "pause");
  else if (action == "cancel" && timerState != TimerState::Ringing) timerState = TimerState::Off;
  else if (action == "stop" && timerState == TimerState::Ringing) return stopTimerRing(), true;
  else if (action == "sound" && value >= 0 && value < TIMER_SOUND_COUNT) {
    cfg.timerSound = value;
    saveConfig(cfg);
  } else if (action == "preview" && value >= 0 && value < TIMER_SOUND_COUNT && !anyRinging()) {
    voiceStart = 0;
    voiceResumeRadio = false;
    dropCast();
    radioHalted("preview");
    audioSynth((Synth)value);
    previewUntil = millis() + TIMER_PREVIEW_MS;
    return true;
  }
  else return false;
  if (screen == Screen::Timer) showTimer();
  return true;
}

const char* appTimerSoundName(int i) { return TIMER_SOUNDS[i]; }

uint8_t appTimerState() { return (uint8_t)timerState; }
uint32_t appTimerLeft() { return (timerRemaining() + 999) / 1000; }

void appOta(int percent) {
  if (percent == 0) {
    screen = Screen::Updating;
    radioOn = false;
    previewUntil = 0;
    voiceStart = 0;
    dropCast();
    audioStop();
    ui::clear(lcd);
    ui::retryIcon(lcd, X(160), S(70), ui::dim(TFT_CYAN));
    ui::label(lcd, "Updating", X(160), S(120));
    lcd.drawRect(X(40), S(150), S(240), S(20), ui::dim(TFT_CYAN));
  } else if (percent > 0 && percent < 100) {
    lcd.fillRect(X(42), S(152), S(236) * percent / 100, S(16), ui::dim(TFT_CYAN));
  } else if (percent == 100) {
    lcd.fillRect(X(42), S(152), S(236), S(16), ui::dim(TFT_GREEN));
    delay(500);
    ESP.restart();
  } else if (screen == Screen::Updating) {
    showClock();
  }
}

bool appReboot(uint32_t delayMs) {
  if (screen == Screen::Updating) return false;
  rebootAt = (millis() + delayMs) | 1;
  return true;
}

static void rebootTick() {
  if ((restartArmedAt && millis() - restartArmedAt > 3000) || (certArmedAt && millis() - certArmedAt > 3000)) {
    restartArmedAt = certArmedAt = 0;
    if (screen == Screen::Settings) drawSettingsList();
  }
  if (!rebootAt || (int32_t)(millis() - rebootAt) < 0) return;
  markFirmwareValid();
  audioStop();
  ui::clear(lcd);
  ui::retryIcon(lcd, X(160), S(90), ui::dim(TFT_CYAN));
  ui::label(lcd, "Restarting...", X(160), S(140));
  delay(400);
  ESP.restart();
}

bool appShowScreen(const String& name) {
  if (anyRinging()) return false;
  if (name == "clock") showClock();
  else if (name == "alarms") showAlarmList();
  else if (name == "settings") openSettings();
  else if (name == "radio") showRadio();
  else if (name == "timer") showTimer();
  else return false;
  return true;
}

void appReadRows(int y, int h, uint16_t* rgb565) { lcd.readRect(0, y, lcd.width(), h, (lgfx::rgb565_t*)rgb565); }

void appSetName(const char* name) {
  strlcpy(cfg.name, name, sizeof cfg.name);
  saveConfig(cfg);
}

void appSetMinimalFace(uint8_t on) {
  cfg.minimalFace = on;
  saveConfig(cfg);
  iconsShown = false;
  if (screen == Screen::Settings) drawSettingsList();
  if (screen == Screen::Clock) showClock();
}

void appSetAnimations(uint8_t on) {
  cfg.animations = on;
  saveConfig(cfg);
  if (screen == Screen::Settings) drawSettingsList();
}

uint32_t appFrameUs() { return animating() ? frameUs : 0; }
uint32_t appLoopMs() { return loopMs; }

void appSetDlna(bool on) {
  cfg.dlna = on;
  saveConfig(cfg);
  if (screen == Screen::Settings) drawSettingsList();
  if (on) return dlnaBegin();
  appCastStop();
  dlnaStop();
}

void appRadioSelect(int index) {
  if (anyRinging() || index < 0 || index >= stations.count) return;
  cfg.radioIndex = index;
  saveConfig(cfg);
  previewUntil = 0;
  playRadio();
  if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
}

bool appCastPlay(const char* url, const char* title, bool dlna) {
  if (anyRinging()) return false;
  previewUntil = 0;
  voiceStart = 0;
  voiceResumeRadio = false;
  voiceResumeCast = false;
  radioHalted(dlna ? "cast" : "url");
  castOn = true;
  castPaused = false;
  castHeard = false;
  castStart = castLastHeard = millis();
  castUrl = url;
  castTitle = title;
  castDlna = dlna;
  audioPlay(url);
  Serial.printf("cast: %s\n", title);
  if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
  return true;
}

void appCastPause(bool pause) {
  if (!castOn || castPaused == pause) return;
  castPaused = pause;
  castLastHeard = millis();
  audioPause(pause);
  if (screen == Screen::Radio) drawStation();
}

void appCastStop() {
  voiceResumeCast = false;
  if (!castOn) return;
  dropCast();
  audioStop();
  if (screen == Screen::Radio || screen == Screen::Clock) refreshScreen();
}

CastState appCastState() {
  if (voiceResumeCast) return CastState::Paused;
  if (!castOn) return CastState::Stopped;
  if (castPaused) return CastState::Paused;
  return castHeard ? CastState::Playing : CastState::Loading;
}

const char* appCastTitle() { return castTitle.c_str(); }
const char* appCastSource() { return castDlna ? "DLNA" : "URL"; }
