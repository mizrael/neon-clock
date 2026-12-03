#include "store.hpp"

#include <Preferences.h>

void loadConfig(Config& cfg) {
  Preferences p;
  p.begin("clock", false);
  size_t n = p.isKey("cfg") ? p.getBytesLength("cfg") : 0;
  if (n > 0 && n <= sizeof(Config)) {
    Config c;
    if (p.getBytes("cfg", &c, n) == n && c.alarmHour < 24 && c.alarmMinute < 60 &&
        c.volume >= 1 && c.volume <= VOLUME_MAX && c.brightness >= 1 && c.brightness <= BRIGHTNESS_MAX && c.alarmSound >= -4 && c.theme < THEME_COUNT)
      cfg = c;
  }
  p.end();
}

void saveConfig(const Config& cfg) {
  Preferences p;
  p.begin("clock", false);
  p.putBytes("cfg", &cfg, sizeof cfg);
  p.end();
}

static bool validAlarm(const AlarmEntry& a) {
  return a.hour < 24 && a.minute < 60 && a.days <= ALL_DAYS && a.sound >= -4;
}

static uint32_t revision;

uint32_t alarmsRevision() { return revision; }

void saveAlarms(const AlarmList& list) {
  revision++;
  Preferences p;
  p.begin("clock", false);
  p.putBytes("alarms", &list, sizeof list);
  p.end();
}

void loadAlarms(AlarmList& list, const Config& legacy) {
  Preferences p;
  p.begin("clock", false);
  AlarmList l;
  bool ok = p.isKey("alarms") && p.getBytesLength("alarms") == sizeof l && p.getBytes("alarms", &l, sizeof l) == sizeof l &&
            l.version == 1 && l.count <= MAX_ALARMS;
  for (int i = 0; ok && i < l.count; i++) ok = validAlarm(l.items[i]);
  p.end();
  if (ok) {
    list = l;
    return;
  }
  list = AlarmList();
  list.count = 1;
  AlarmEntry& a = list.items[0];
  a.hour = legacy.alarmHour;
  a.minute = legacy.alarmMinute;
  a.on = legacy.alarmOn;
  a.days = ALL_DAYS;
  a.sound = legacy.alarmSound;
  saveAlarms(list);
}
