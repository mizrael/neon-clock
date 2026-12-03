#pragma once

#include <Arduino.h>

#include "display.hpp"

bool loadCreds(String& ssid, String& pass);
bool connectWifi(const String& ssid, const String& pass);

enum class SetupResult { Connected, Failed, Cancelled };

SetupResult runSetup(LGFX& lcd, bool cancellable);
