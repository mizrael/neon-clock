#include "touch.hpp"

#include <Arduino.h>

Touch touchPoll(LGFX& lcd, int& x, int& y) {
  static bool down = false;
  static uint32_t next = 0;
  static int lastX, lastY;
  int px, py;
  bool pressed = boardTouch(lcd, px, py);
  if (pressed) {
    lastX = px;
    lastY = py;
  }
  Touch ev = Touch::None;
  if (pressed && !down) {
    ev = Touch::Tap;
    next = millis() + 500;
  } else if (pressed && millis() >= next) {
    ev = Touch::Repeat;
    next = millis() + 120;
  } else if (pressed) {
    ev = Touch::Move;
  } else if (down) {
    ev = Touch::Release;
  }
  down = pressed;
  x = lastX;
  y = lastY;
  return ev;
}

bool touchTap(LGFX& lcd, int& x, int& y) { return touchPoll(lcd, x, y) == Touch::Tap; }
