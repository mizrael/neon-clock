#pragma once

#include <Arduino.h>

void webBegin();
void webStop();
void webLoop();
bool webValidStreamUrl(const String& u);
