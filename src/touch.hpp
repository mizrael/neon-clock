#pragma once

#include "board.hpp"

enum class Touch { None, Tap, Repeat, Move, Release };

bool boardTouch(LGFX& lcd, int& x, int& y);
Touch touchPoll(LGFX& lcd, int& x, int& y);
bool touchTap(LGFX& lcd, int& x, int& y);
