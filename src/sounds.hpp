#pragma once

#include <Arduino.h>

static const size_t CUSTOM_SOUND_MAX = 4 * 1024 * 1024;

bool soundsBegin();
String customSoundPath();
void deleteCustomSound();
