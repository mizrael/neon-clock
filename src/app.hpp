#pragma once

#include <stdint.h>

#include "stations.hpp"
#include "store.hpp"

const Config& appConfig();
const StationList& appStations();
bool appRadioOn();
bool appRinging();
const char* appSoundName(int8_t sound);
const AlarmList& appAlarms();
bool appSaveAlarm(int index, const AlarmEntry& a);
bool appDeleteAlarm(int index);
void appPreview(int8_t sound);
void appSetVolume(uint8_t level);
void appSetBrightness(uint8_t level);
void appSetTheme(uint8_t theme);
void appSetDlna(bool on);
void appSetAnimations(uint8_t on);
void appSetMinimalFace(uint8_t on);
uint32_t appFrameUs();
uint32_t appLoopMs();
void appSetName(const char* name);
bool appShowScreen(const String& name);
void appOta(int percent);
bool appReboot(uint32_t delayMs);
bool appTimer(const String& action, long minutes);
uint8_t appTimerState();
const char* appTimerSoundName(int i);
uint32_t appTimerLeft();
void appReadRows(int y, int h, uint16_t* rgb565);
void appSetPlace(float lat, float lon, const char* name);
void appSetUnits(uint8_t fahrenheit);
void appRadioPlay(bool on);
void appRadioStep(int delta);
void appRadioSelect(int index);
void appRing(bool snooze);
bool appAddStation(const char* name, const char* url);
void appRemoveStation(int index);
bool appMoveStation(int from, int to);
void appSoundChanged();
void appPinChanged();

enum class CastState { Stopped, Loading, Playing, Paused };

bool appCastPlay(const char* url, const char* title, bool dlna = true);
void appCastPause(bool pause);
void appCastStop();
CastState appCastState();
const char* appCastTitle();
const char* appCastSource();
void appPlayVoice(const char* path);
const char* appVoiceStatus();
void appVoiceStatus(const char* status);
