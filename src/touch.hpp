#pragma once

#include "display.hpp"

enum class Touch { None, Tap, Repeat };

Touch touchPoll(LGFX& lcd, int& x, int& y);
bool touchTap(LGFX& lcd, int& x, int& y);
