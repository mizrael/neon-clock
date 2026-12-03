#pragma once

#include <time.h>

#include "store.hpp"

class Alarm {
 public:
  int due(const AlarmList& list, time_t now);
  void snooze(int index, time_t now);
  void cancel() { snoozeAt_ = 0; }
  void cancel(int index);
  void removed(int index);

 private:
  time_t lastMinute_[MAX_ALARMS] = {};
  time_t snoozeAt_ = 0;
  int snoozeIndex_ = -1;
};

uint8_t dayBit(const struct tm& t);
bool nextAlarm(const AlarmList& list, time_t now, time_t& at);
