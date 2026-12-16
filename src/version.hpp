#pragma once
#include <Arduino.h>
#include <esp_app_desc.h>

#ifndef FW_VERSION_CODE
#define FW_VERSION_CODE 0
#endif

static_assert(FW_VERSION_CODE >= 0 && FW_VERSION_CODE <= 999999999, "FW_VERSION_CODE out of range");

inline String fwVersion() {
  const uint32_t c = FW_VERSION_CODE;
  if (!c) return "dev";
  return "v" + String(c / 1000000) + "." + String(c / 1000 % 1000) + "." + String(c % 1000);
}

inline String fwHash() {
  char sha[9];
  esp_app_get_elf_sha256(sha, sizeof sha);
  return sha;
}
