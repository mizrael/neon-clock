#pragma once

#include <stdint.h>

enum class Synth : uint8_t { Beep, Chime, Rising, Bell, Marimba, Ring };

bool audioBegin();
void audioSetVolume(uint8_t level, uint8_t max);
void audioTone(uint16_t freq, uint16_t ms);
void audioSynth(Synth kind);
void audioPlay(const char* url);
void audioPlayFile(const char* path, bool loop = true);
bool audioIdle();
void audioStop();
bool audioPlaying();
bool audioRunning();
void audioPause(bool pause);
void audioPosition(uint32_t& pos, uint32_t& dur);
