#include "store.hpp"

#include <Preferences.h>
#include <math.h>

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
  cfg.place[sizeof cfg.place - 1] = 0;
  if (!(fabsf(cfg.lat) <= 90 && fabsf(cfg.lon) <= 180)) cfg.place[0] = 0;
  if (cfg.timerSound >= TIMER_SOUND_COUNT) cfg.timerSound = 3;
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

struct AlarmListV1 {
  uint8_t version, count;
  struct {
    uint8_t hour, minute;
    bool on;
    uint8_t days;
    int8_t sound;
  } items[MAX_ALARMS];
};

static bool readV1(Preferences& p, AlarmList& l) {
  AlarmListV1 v;
  if (p.getBytesLength("alarms") != sizeof v || p.getBytes("alarms", &v, sizeof v) != sizeof v || v.version != 1) return false;
  l.count = v.count;
  for (int i = 0; i < MAX_ALARMS; i++) {
    AlarmEntry& a = l.items[i];
    a.hour = v.items[i].hour;
    a.minute = v.items[i].minute;
    a.on = v.items[i].on;
    a.days = v.items[i].days;
    a.sound = v.items[i].sound;
    a.gentle = false;
  }
  return true;
}

void loadAlarms(AlarmList& list, const Config& legacy) {
  Preferences p;
  p.begin("clock", false);
  AlarmList l;
  bool ok = p.isKey("alarms") &&
            ((p.getBytesLength("alarms") == sizeof l && p.getBytes("alarms", &l, sizeof l) == sizeof l && l.version == 2) || readV1(p, l)) &&
            l.count <= MAX_ALARMS;
  bool migrated = ok && p.getBytesLength("alarms") != sizeof l;
  for (int i = 0; ok && i < l.count; i++) ok = validAlarm(l.items[i]);
  p.end();
  if (ok) {
    list = l;
    if (migrated) saveAlarms(list);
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
