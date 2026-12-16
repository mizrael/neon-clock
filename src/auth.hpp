#pragma once

#include <Arduino.h>

void authBegin();
bool authEnabled();
String authPin();
String authToken();
void authReset();
bool authSetPin(const String& pin, bool enabled);
bool authCheckPin(const String& pin);
bool authCheckCookie(const String& cookieHeader);
bool authAgentEnabled();
String authAgentToken();
bool authAgentSet(bool on);
void authStartPairing();
const char* authPairingPin();
bool authExpirePairing();
bool authPairAgent(const String& candidate);
bool authCheckAgent(const String& bearer);
