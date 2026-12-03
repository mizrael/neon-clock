#include "touch.hpp"

#include <Arduino.h>

static const int XP = 17, XM = 9, YP = 8, YM = 18;
static const int M = 20;
static const int TL_X = 588, TL_Y = 3307, TR_X = 2912, BL_Y = 824;
static const int PRESS_Z = 1500;

static int readAxis(int hi, int lo, int sense, int other) {
  pinMode(other, INPUT);
  pinMode(sense, INPUT);
  pinMode(hi, OUTPUT);
  pinMode(lo, OUTPUT);
  digitalWrite(hi, HIGH);
  digitalWrite(lo, LOW);
  delayMicroseconds(20);
  return analogRead(sense);
}

static bool readRaw(LGFX& lcd, int& rx, int& ry) {
  lcd.releaseBus();
  rx = readAxis(XP, XM, YP, YM);
  ry = readAxis(YP, YM, XM, XP);
  pinMode(XP, OUTPUT);
  digitalWrite(XP, LOW);
  pinMode(YM, OUTPUT);
  digitalWrite(YM, HIGH);
  pinMode(XM, INPUT);
  pinMode(YP, INPUT);
  delayMicroseconds(20);
  int z = 4095 - (analogRead(YP) - analogRead(XM));
  for (int p : {XP, XM, YP, YM}) pinMode(p, INPUT);
  lcd.initBus();
  return z > PRESS_Z && z < 4000;
}

Touch touchPoll(LGFX& lcd, int& x, int& y) {
  static bool down = false;
  static uint32_t next = 0;
  int rx, ry;
  bool pressed = readRaw(lcd, rx, ry);
  Touch ev = Touch::None;
  if (pressed && !down) {
    ev = Touch::Tap;
    next = millis() + 500;
  } else if (pressed && millis() >= next) {
    ev = Touch::Repeat;
    next = millis() + 120;
  }
  down = pressed;
  if (ev == Touch::None) return ev;
  x = constrain(M + (long)(rx - TL_X) * (lcd.width() - 2 * M) / (TR_X - TL_X), 0, lcd.width() - 1);
  y = constrain(M + (long)(ry - TL_Y) * (lcd.height() - 2 * M) / (BL_Y - TL_Y), 0, lcd.height() - 1);
  return ev;
}

bool touchTap(LGFX& lcd, int& x, int& y) { return touchPoll(lcd, x, y) == Touch::Tap; }
