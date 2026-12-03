#pragma once

#include <Arduino.h>

void authBegin();
bool authEnabled();
String authPin();
String authToken();
void authReset();
bool authSetPin(const String& pin, bool enabled);
bool authCheckPin(const String& pin);
bool authCheckToken(const String& token);
