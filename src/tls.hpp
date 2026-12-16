#pragma once

#include <stddef.h>
#include <stdint.h>

bool tlsTryReserve();
void tlsRelease();

bool tlsBegin(const char* name);
bool tlsRegenerate(const char* name);
const uint8_t* tlsCert(size_t& len);
uint32_t tlsKey();
const char* tlsFingerprint();
const char* tlsHostname();
