#pragma once

#include <stdint.h>

struct Weather {
  bool valid = false;
  float temp = 0, hi = 0, lo = 0;
  int code = 0;
  bool day = true;
  uint32_t at = 0;
};

void weatherLoop(bool allowed);
void weatherRefresh();
bool weatherBusy();
bool weatherTake();
const Weather& weatherNow();
