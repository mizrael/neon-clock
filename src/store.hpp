#pragma once

#include <Arduino.h>
#include <stdint.h>

struct Config {
  uint8_t alarmHour = 7;
  uint8_t alarmMinute = 0;
  bool alarmOn = false;
  uint8_t volume = 5;
  uint8_t brightness = 5;
  int8_t alarmSound = -1;
  uint8_t radioIndex = 0;
  uint8_t theme = 0;
  bool dlna = true;
  bool fahrenheit = false;
  float lat = 0, lon = 0;
  char place[32] = "";
  uint8_t timerSound = 3;
  char name[25] = "";
  bool animations = false;
  bool minimalFace = false;
};

static const uint8_t VOLUME_MAX = 10;
static const uint8_t BRIGHTNESS_MAX = 5;
static const uint8_t THEME_COUNT = 4;
static const uint8_t TIMER_SOUND_COUNT = 6;

static const int MAX_ALARMS = 6;
static const uint8_t ALL_DAYS = 0x7F;

struct AlarmEntry {
  uint8_t hour = 7;
  uint8_t minute = 0;
  bool on = true;
  uint8_t days = 0;
  int8_t sound = -1;
  bool gentle = true;
};

struct AlarmList {
  uint8_t version = 2;
  uint8_t count = 0;
  AlarmEntry items[MAX_ALARMS];
};

void loadAlarms(AlarmList& list, const Config& legacy);
void saveAlarms(const AlarmList& list);
uint32_t alarmsRevision();
void loadConfig(Config& cfg);
bool validName(const char* name);
String macSuffix();
String displayName(const char* name);
void saveConfig(const Config& cfg);
