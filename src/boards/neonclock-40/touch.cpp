#include "touch.hpp"

bool boardTouch(LGFX& lcd, int& x, int& y) { return lcd.getTouch(&x, &y) > 0; }
