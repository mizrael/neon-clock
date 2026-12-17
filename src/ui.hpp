#pragma once

#include "board.hpp"
#include "layout.hpp"
#include "store.hpp"

namespace ui {

using layout::S;
using layout::X;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); }

struct Theme {
  uint16_t bands[6];
  uint8_t bandCount;
  uint16_t sunTop, sunBottom, grid;
  uint16_t text, accent, glow, button;
  bool decor, chrome, square, amber;
  uint16_t ringBg, ringDigits, ringGlow, snoozeFill, snoozeIcon, stopFill, stopIcon;
};

static const Theme THEMES[3] = {
    {{rgb(13, 2, 33), rgb(26, 11, 61), rgb(43, 15, 85), rgb(74, 20, 95)}, 4, rgb(255, 210, 63), rgb(255, 42, 109),
     rgb(255, 47, 214), rgb(255, 255, 255), rgb(5, 217, 232), rgb(5, 217, 232), rgb(30, 12, 60), true, false, false, false,
     rgb(13, 2, 33), rgb(255, 255, 255), rgb(255, 42, 109), rgb(5, 217, 232), rgb(13, 2, 33), rgb(255, 42, 109), rgb(255, 255, 255)},
    {{rgb(30, 11, 58), rgb(74, 22, 96), rgb(122, 31, 110), rgb(190, 60, 112), rgb(255, 93, 115), rgb(255, 162, 76)}, 6,
     rgb(255, 243, 161), rgb(255, 107, 61), rgb(255, 179, 224), rgb(255, 243, 248), rgb(255, 210, 63), rgb(42, 15, 69),
     rgb(59, 20, 88), true, true, false, false, rgb(42, 15, 69), rgb(255, 210, 63), rgb(255, 107, 61), rgb(255, 210, 63),
     rgb(42, 15, 69), rgb(255, 42, 109), rgb(255, 255, 255)},
    {{0}, 1, 0, 0, 0, rgb(255, 176, 0), rgb(255, 176, 0), rgb(255, 176, 0), 0, false, false, true, true, 0, rgb(255, 176, 0),
     rgb(255, 176, 0), rgb(255, 176, 0), 0, rgb(255, 176, 0), 0},
};

inline uint8_t& themeIndex() {
  static uint8_t index = 0;
  return index;
}

inline const Theme& theme() { return THEMES[themeIndex() < 3 ? themeIndex() : 0]; }

inline uint8_t& brightness() {
  static uint8_t level = BRIGHTNESS_MAX;
  return level;
}

inline uint16_t lerp(uint16_t a, uint16_t b, int num, int den) {
  int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F, br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  return ((ar + (br - ar) * num / den) << 11) | ((ag + (bg - ag) * num / den) << 5) | (ab + (bb - ab) * num / den);
}

inline uint16_t scale(uint16_t c) {
  uint8_t l = brightness();
  return board::BACKLIGHT_PWM || l >= BRIGHTNESS_MAX ? c : lerp(0, c, l, BRIGHTNESS_MAX);
}

inline uint16_t tint(uint16_t c) {
  if (!theme().amber || c == 0) return c;
  int lum = ((c >> 11) * 2 * 3 + ((c >> 5) & 0x3F) * 6 + (c & 0x1F) * 2) * 255 / (63 * 10);
  return lerp(0, rgb(255, 176, 0), lum < 140 ? 140 : lum, 255);
}

inline uint16_t dim(uint16_t c) { return scale(tint(c)); }

inline uint16_t buttonBg() { return theme().amber ? 0 : scale(theme().button); }

inline uint16_t bandColor(int y) {
  const Theme& t = theme();
  if (t.bandCount < 2) return scale(t.bands[0]);
  int pos = y * (t.bandCount - 1), i = pos / board::HEIGHT;
  if (i >= t.bandCount - 1) return scale(t.bands[t.bandCount - 1]);
  return scale(lerp(t.bands[i], t.bands[i + 1], pos % board::HEIGHT, board::HEIGHT));
}

inline void background(lgfx::LovyanGFX& g, int x, int y, int w, int h, int screenY) {
  constexpr int B = S(8);
  for (int row = y; row < y + h;) {
    int band = ((screenY + row - y) / B + 1) * B - (screenY + row - y);
    int n = band < y + h - row ? band : y + h - row;
    g.fillRect(x, row, w, n, bandColor(screenY + row - y));
    row += n;
  }
}

inline void clear(lgfx::LovyanGFX& lcd) { background(lcd, 0, 0, lcd.width(), lcd.height(), 0); }

inline void clearRect(lgfx::LovyanGFX& lcd, int x, int y, int w, int h) { background(lcd, x, y, w, h, y); }

inline void font(lgfx::LovyanGFX& g, const lgfx::IFont* f) {
  if constexpr (!layout::SCALED) {
    g.setFont(f);
  } else {
    g.setTextSize(1);
    if (f == &fonts::Font2) g.setFont(&fonts::DejaVu18);
    else if (f == &fonts::FreeSans9pt7b) g.setFont(&fonts::FreeSans12pt7b);
    else if (f == &fonts::FreeSans12pt7b) g.setFont(&fonts::FreeSans18pt7b);
    else if (f == &fonts::FreeSansBold12pt7b) g.setFont(&fonts::FreeSansBold18pt7b);
    else if (f == &fonts::FreeSansBold18pt7b) g.setFont(&fonts::FreeSansBold24pt7b);
    else g.setFont(f);
    if (f == &fonts::Font7) g.setTextSize(4.0f / 3);
  }
}

inline void sun(lgfx::LovyanGFX& g, int cx, int baseY, int r, int drift = 0) {
  const Theme& t = theme();
  if (!t.decor) return;
  for (int dy = r; dy >= 0; dy--) {
    int f = r - dy;
    if (f * 100 / r > 55 && (((f * 100 / r - 55) * 40 + drift) / 100) % 3 == 0) continue;
    int dx = 0;
    while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
    g.drawFastHLine(cx - dx, baseY - dy, 2 * dx + 1, scale(lerp(t.sunTop, t.sunBottom, f, r)));
  }
}

inline void grid(lgfx::LovyanGFX& lcd, int y0, int y1, float phase = 0) {
  const Theme& t = theme();
  if (!t.decor) return clearRect(lcd, 0, y0, lcd.width(), y1 - y0);
  lcd.fillRect(0, y0, lcd.width(), y1 - y0, scale(lerp(0, t.bands[0], 7, 10)));
  uint16_t c = scale(t.grid);
  for (int k = 0;; k++) {
    float u = k + phase;
    int y = y0 + (int)((u * u + 2 * u) * board::SCALE_NUM / board::SCALE_DEN);
    if (y >= y1) break;
    lcd.drawFastHLine(0, y, lcd.width(), c);
  }
  for (int k = -12; k <= 12; k++) lcd.drawLine(X(160) + S(k * 14), y0, X(160) + S(k * 60), y1, c);
}

inline void stripe(lgfx::LovyanGFX& lcd, int y) {
  static const uint16_t c[6] = {rgb(232, 50, 62), rgb(245, 130, 32), rgb(253, 209, 3), rgb(74, 183, 72), rgb(42, 155, 216), rgb(143, 76, 159)};
  for (int i = 0; i < S(6); i++) lcd.drawFastHLine(0, y + i, lcd.width(), scale(c[i * 6 / S(6)]));
}

using Icon = void (*)(lgfx::LovyanGFX&, int cx, int cy, uint16_t color);

inline void wifiIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int r : {S(8), S(16), S(24)}) lcd.fillArc(cx, cy + S(10), r, r + S(3), 225, 315, c);
  lcd.fillCircle(cx, cy + S(10), S(3), c);
}

inline void closeIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int d = -1; d <= 1; d++) {
    lcd.drawLine(cx - S(10) + d, cy - S(10), cx + S(10) + d, cy + S(10), c);
    lcd.drawLine(cx - S(10) + d, cy + S(10), cx + S(10) + d, cy - S(10), c);
  }
}

inline void backIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(4), cy - S(2), S(16), S(5), c);
  lcd.fillTriangle(cx - S(13), cy, cx - S(2), cy - S(11), cx - S(2), cy + S(11), c);
}

inline void checkIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int d = -1; d <= 1; d++) {
    lcd.drawLine(cx - S(12), cy + d, cx - S(4), cy + S(8) + d, c);
    lcd.drawLine(cx - S(4), cy + S(8) + d, cx + S(12), cy - S(8) + d, c);
  }
}

inline void retryIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillArc(cx, cy, S(10), S(13), 40, 330, c);
  lcd.fillTriangle(cx + S(6), cy - S(14), cx + S(16), cy - S(4), cx + S(4), cy - S(2), c);
}

inline void plusIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(10), cy - S(2), S(20), S(4), c);
  lcd.fillRect(cx - S(2), cy - S(10), S(4), S(20), c);
}

inline void minusIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) { lcd.fillRect(cx - S(10), cy - S(2), S(20), S(4), c); }

inline void gearIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int a = 0; a < 360; a += 45) lcd.fillArc(cx, cy, S(9), S(14), a - 12, a + 12, c);
  lcd.fillCircle(cx, cy, S(10), c);
  lcd.fillCircle(cx, cy, S(4), buttonBg());
}

inline void bellIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillCircle(cx, cy - S(3), S(9), c);
  lcd.fillRect(cx - S(9), cy - S(3), S(18), S(10), c);
  lcd.fillRect(cx - S(13), cy + S(6), S(26), S(3), c);
  lcd.fillCircle(cx, cy + S(12), S(3), c);
}

inline void speakerIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(12), cy - S(5), S(7), S(10), c);
  lcd.fillTriangle(cx - S(6), cy, cx + S(2), cy - S(11), cx + S(2), cy + S(11), c);
  lcd.fillArc(cx + S(2), cy, S(7), S(9), 315, 45, c);
  lcd.fillArc(cx + S(2), cy, S(12), S(14), 315, 45, c);
}

inline void sunIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillCircle(cx, cy, S(6), c);
  for (int a = 0; a < 360; a += 45) lcd.fillArc(cx, cy, S(9), S(13), a - 6, a + 6, c);
}

inline void snoozeIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  font(lcd, &fonts::FreeSansBold18pt7b);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(c);
  lcd.drawString("Zz", cx, cy);
}

inline void radioIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.drawRoundRect(cx - S(14), cy - S(6), S(28), S(18), S(3), c);
  lcd.drawRoundRect(cx - S(14) + 1, cy - S(6) + 1, S(28) - 2, S(18) - 2, S(3), c);
  lcd.fillCircle(cx + S(6), cy + S(3), S(4), c);
  lcd.fillRect(cx - S(10), cy - S(1), S(9), S(2), c);
  lcd.fillRect(cx - S(10), cy + S(4), S(9), S(2), c);
  lcd.drawLine(cx - S(8), cy - S(7), cx + S(8), cy - S(14), c);
}

inline void playIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) { lcd.fillTriangle(cx - S(8), cy - S(12), cx - S(8), cy + S(12), cx + S(12), cy, c); }

inline void stopIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) { lcd.fillRect(cx - S(10), cy - S(10), S(20), S(20), c); }

inline void prevIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(12), cy - S(10), S(4), S(20), c);
  lcd.fillTriangle(cx + S(10), cy - S(10), cx + S(10), cy + S(10), cx - S(6), cy, c);
}

inline void nextIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx + S(8), cy - S(10), S(4), S(20), c);
  lcd.fillTriangle(cx - S(10), cy - S(10), cx - S(10), cy + S(10), cx + S(6), cy, c);
}

inline void noteIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillEllipse(cx - S(6), cy + S(8), S(6), S(4), c);
  lcd.fillRect(cx - S(1), cy - S(12), S(3), S(20), c);
  lcd.fillTriangle(cx + S(2), cy - S(12), cx + S(10), cy - S(6), cx + S(2), cy - S(4), c);
}

inline void voiceFailIcon(lgfx::LovyanGFX& lcd, int cx, int cy) {
  speakerIcon(lcd, cx, cy, dim(TFT_RED));
  for (int d = -1; d <= 1; d++) {
    lcd.drawLine(cx + S(8) + d, cy - S(8), cx + S(18) + d, cy + S(8), dim(TFT_RED));
    lcd.drawLine(cx + S(8) + d, cy + S(8), cx + S(18) + d, cy - S(8), dim(TFT_RED));
  }
}

inline void trashIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(10), cy - S(10), S(20), S(3), c);
  lcd.fillRect(cx - S(4), cy - S(13), S(8), S(3), c);
  lcd.fillRect(cx - S(8), cy - S(5), S(16), S(18), c);
  for (int dx : {S(-4), 0, S(4)}) lcd.fillRect(cx + dx - 1, cy - S(2), S(2), S(12), buttonBg());
}

inline void sunriseIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillArc(cx, cy + S(6), 0, S(8), 180, 360, c);
  for (int a = 200; a <= 340; a += 35) lcd.fillArc(cx, cy + S(6), S(11), S(16), a - 7, a + 7, c);
  lcd.fillRect(cx - S(15), cy + S(8), S(31), S(3), c);
}

inline void cloudIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillCircle(cx - S(6), cy + S(3), S(6), c);
  lcd.fillCircle(cx + S(1), cy - S(2), S(7), c);
  lcd.fillCircle(cx + S(7), cy + S(3), S(5), c);
  lcd.fillRect(cx - S(6), cy + S(3), S(13), S(6), c);
}

inline void weatherIcon(lgfx::LovyanGFX& lcd, int cx, int cy, int code, bool day, bool stale) {
  uint16_t grey = dim(stale ? TFT_DARKGREY : TFT_LIGHTGREY), sun = dim(stale ? TFT_DARKGREY : TFT_YELLOW),
           wet = dim(stale ? TFT_DARKGREY : TFT_CYAN);
  if (code <= 1) {
    if (day) return sunIcon(lcd, cx, cy, sun);
    return lcd.fillArc(cx, cy, S(5), S(10), 100, 260, sun);
  }
  if (code == 2) {
    lcd.fillCircle(cx + S(5), cy - S(6), S(6), sun);
    return cloudIcon(lcd, cx - S(2), cy + S(2), grey);
  }
  if (code == 3) return cloudIcon(lcd, cx, cy, grey);
  if (code < 50) {
    for (int y : {S(-6), 0, S(6)}) lcd.fillRect(cx - S(11), cy + y, S(22), S(3), grey);
    return;
  }
  cloudIcon(lcd, cx, cy - S(4), grey);
  if (code >= 95) return lcd.fillTriangle(cx + S(2), cy + S(4), cx - S(4), cy + S(13), cx + S(4), cy + S(10), sun);
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  for (int dx : {S(-6), 0, S(6)}) {
    if (snow) lcd.fillCircle(cx + dx, cy + S(10), S(2), dim(TFT_WHITE));
    else lcd.drawLine(cx + dx + S(1), cy + S(7), cx + dx - S(2), cy + S(13), wet);
  }
}

inline void hourglassIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(9), cy - S(13), S(19), S(3), c);
  lcd.fillRect(cx - S(9), cy + S(11), S(19), S(3), c);
  lcd.fillTriangle(cx - S(7), cy - S(10), cx + S(7), cy - S(10), cx, cy, c);
  lcd.fillTriangle(cx - S(7), cy + S(10), cx + S(7), cy + S(10), cx, cy, c);
}

inline void pencilIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int d = -2; d <= 2; d++) lcd.drawLine(cx - S(9) + d, cy + S(9), cx + S(7) + d, cy - S(7), c);
  lcd.fillTriangle(cx - S(13), cy + S(13), cx - S(11), cy + S(6), cx - S(6), cy + S(11), c);
  lcd.fillRect(cx + S(7), cy - S(13), S(6), S(6), c);
}

inline void pauseIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(9), cy - S(11), S(6), S(22), c);
  lcd.fillRect(cx + S(3), cy - S(11), S(6), S(22), c);
}

inline void minimalIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.drawRoundRect(cx - S(13), cy - S(10), S(27), S(21), S(3), c);
  lcd.drawRoundRect(cx - S(13) + 1, cy - S(10) + 1, S(27) - 2, S(21) - 2, S(3), c);
  lcd.fillRect(cx - S(7), cy - S(2), S(15), S(4), c);
}

inline void waveIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  for (int row = -8; row <= 8; row += 8)
    for (int x = -12; x < 12; x++) {
      int y0 = cy + S(row) + (int)(S(3) * sinf((x) * 0.5f)), y1 = cy + S(row) + (int)(S(3) * sinf((x + 1) * 0.5f));
      lcd.drawLine(cx + S(x), y0, cx + S(x + 1), y1, c);
      lcd.drawLine(cx + S(x), y0 + 1, cx + S(x + 1), y1 + 1, c);
    }
}

inline void upIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) { lcd.fillTriangle(cx - S(11), cy + S(6), cx + S(11), cy + S(6), cx, cy - S(7), c); }

inline void downIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) { lcd.fillTriangle(cx - S(11), cy - S(6), cx + S(11), cy - S(6), cx, cy + S(7), c); }

inline void lockIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.fillRect(cx - S(8), cy - S(2), S(17), S(13), c);
  lcd.fillArc(cx, cy - S(4), S(4), S(7), 180, 360, c);
  lcd.fillRect(cx - S(7), cy - S(4), S(3), S(3), c);
  lcd.fillRect(cx + S(5), cy - S(4), S(3), S(3), c);
}

inline void castIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.drawRect(cx - S(12), cy - S(10), S(25), S(19), c);
  lcd.drawRect(cx - S(12) + 1, cy - S(10) + 1, S(25) - 2, S(19) - 2, c);
  lcd.fillRect(cx - S(14), cy + S(2), S(6), S(8), buttonBg());
  lcd.fillArc(cx - S(12), cy + S(9), S(4), S(6), 270, 360, c);
  lcd.fillArc(cx - S(12), cy + S(9), S(9), S(11), 270, 360, c);
}

inline void paletteIcon(lgfx::LovyanGFX& lcd, int cx, int cy, uint16_t c) {
  lcd.drawCircle(cx, cy, S(12), c);
  lcd.drawCircle(cx, cy, S(12) - 1, c);
  lcd.fillCircle(cx - S(5), cy - S(4), S(3), dim(rgb(255, 42, 109)));
  lcd.fillCircle(cx + S(4), cy - S(5), S(3), dim(rgb(5, 217, 232)));
  lcd.fillCircle(cx - S(5), cy + S(5), S(3), dim(rgb(255, 210, 63)));
}

inline void toggle(lgfx::LovyanGFX& lcd, int x, int y, bool on, uint16_t color) {
  int r = theme().square ? 0 : S(15);
  uint16_t c = on ? dim(color) : dim(TFT_DARKGREY);
  lcd.fillRoundRect(x, y, S(56), S(30), r, buttonBg());
  lcd.drawRoundRect(x, y, S(56), S(30), r, c);
  lcd.drawRoundRect(x + 1, y + 1, S(56) - 2, S(30) - 2, r, c);
  lcd.fillRoundRect(on ? x + S(30) : x + S(4), y + S(4), S(22), S(22), r ? S(11) : 0, c);
}

struct Button {
  int16_t x, y, w, h;
  Icon icon;
  uint16_t color;

  void draw(lgfx::LovyanGFX& lcd, int dy = 0) const {
    int r = theme().square ? 0 : S(8);
    int px = X(x), py = S(y) + dy, pw = S(w), ph = S(h);
    lcd.fillRoundRect(px, py, pw, ph, r, buttonBg());
    lcd.drawRoundRect(px, py, pw, ph, r, dim(color));
    if (theme().square) lcd.drawRect(px + 1, py + 1, pw - 2, ph - 2, dim(color));
    icon(lcd, px + pw / 2, py + ph / 2, dim(color));
  }

  bool hit(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

inline void textButton(lgfx::LovyanGFX& lcd, int x, int y, int w, int h, const char* text, uint16_t color) {
  int r = theme().square ? 0 : S(8);
  int px = X(x), py = S(y), pw = S(w), ph = S(h);
  lcd.fillRoundRect(px, py, pw, ph, r, buttonBg());
  lcd.drawRoundRect(px, py, pw, ph, r, dim(color));
  if (theme().square) lcd.drawRect(px + 1, py + 1, pw - 2, ph - 2, dim(color));
  font(lcd, &fonts::FreeSansBold12pt7b);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(dim(color));
  lcd.drawString(text, px + pw / 2, py + ph / 2);
}

inline void label(lgfx::LovyanGFX& lcd, const char* text, int x, int y, textdatum_t datum = middle_center) {
  font(lcd, &fonts::FreeSans12pt7b);
  lcd.setTextDatum(datum);
  lcd.setTextColor(dim(theme().text));
  lcd.drawString(text, x, y);
}

inline void smallLabel(lgfx::LovyanGFX& lcd, const char* text, int x, int y, textdatum_t datum, uint16_t color) {
  font(lcd, &fonts::Font2);
  lcd.setTextDatum(datum);
  lcd.setTextColor(dim(color));
  lcd.drawString(text, x, y);
}

inline void bigLabel(lgfx::LovyanGFX& lcd, const char* text, int x, int y, uint16_t color) {
  font(lcd, &fonts::Font7);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(dim(color));
  lcd.drawString(text, x, y);
}

inline void bar(lgfx::LovyanGFX& lcd, int x, int y, int w, int h, int value, int max, uint16_t c) {
  int seg = w / max;
  for (int i = 0; i < max; i++)
    lcd.fillRect(x + i * seg, y, seg - S(3), h, i < value ? dim(c) : buttonBg());
}

inline void connecting(lgfx::LovyanGFX& lcd) {
  clear(lcd);
  wifiIcon(lcd, lcd.width() / 2, lcd.height() / 2 - S(20), dim(TFT_YELLOW));
}

}
