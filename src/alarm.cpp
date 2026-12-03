#include "alarm.hpp"

#include <string.h>

uint8_t dayBit(const struct tm& t) { return 1 << ((t.tm_wday + 6) % 7); }

int Alarm::due(const AlarmList& list, time_t now) {
  struct tm t;
  localtime_r(&now, &t);
  time_t minute = ((t.tm_year * 366L + t.tm_yday) * 24 + t.tm_hour) * 60 + t.tm_min;
  int first = -1;
  for (int i = 0; i < list.count; i++) {
    const AlarmEntry& a = list.items[i];
    if (!a.on || a.hour != t.tm_hour || a.minute != t.tm_min || minute == lastMinute_[i]) continue;
    if (a.days && !(a.days & dayBit(t))) continue;
    lastMinute_[i] = minute;
    if (first < 0) first = i;
  }
  if (snoozeAt_ && now >= snoozeAt_) {
    snoozeAt_ = 0;
    if (first < 0) first = snoozeIndex_;
  }
  return first;
}

void Alarm::snooze(int index, time_t now) {
  snoozeIndex_ = index;
  snoozeAt_ = now + 9 * 60;
}

void Alarm::cancel(int index) {
  if (snoozeIndex_ == index) snoozeAt_ = 0;
}

void Alarm::removed(int index) {
  cancel(index);
  if (snoozeIndex_ > index) snoozeIndex_--;
  memmove(&lastMinute_[index], &lastMinute_[index + 1], (MAX_ALARMS - index - 1) * sizeof(time_t));
  lastMinute_[MAX_ALARMS - 1] = 0;
}

bool nextAlarm(const AlarmList& list, time_t now, time_t& at) {
  bool found = false;
  for (int i = 0; i < list.count; i++) {
    const AlarmEntry& a = list.items[i];
    if (!a.on) continue;
    for (int d = 0; d < 8; d++) {
      struct tm t;
      localtime_r(&now, &t);
      t.tm_mday += d;
      t.tm_hour = a.hour;
      t.tm_min = a.minute;
      t.tm_sec = 0;
      t.tm_isdst = -1;
      time_t c = mktime(&t);
      if (c <= now || (a.days && !(a.days & dayBit(t)))) continue;
      if (!found || c < at) at = c;
      found = true;
      break;
    }
  }
  return found;
}
