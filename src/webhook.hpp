#pragma once

#include <Arduino.h>

void hookBegin();
void hookLoop(bool allowed);
void hookEvent(const char* event, const String& detail = "");
String hookUrl();
bool hookOn();
bool hookBusy();
bool hookSet(const String& url, bool on);
