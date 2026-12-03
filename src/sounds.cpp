#include "sounds.hpp"

#include <LittleFS.h>


bool soundsBegin() {
  bool ok = LittleFS.begin(true);
  Serial.printf("LittleFS %s: %u KB free\n", ok ? "mounted" : "failed",
                ok ? (unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) : 0);
  return ok;
}

String customSoundPath() {
  File root = LittleFS.open("/");
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String name = f.name();
    if (name == "alarm.mp3" || name == "alarm.wav") return "/" + name;
  }
  return String();
}

void deleteCustomSound() {
  String path = customSoundPath();
  if (!path.isEmpty()) LittleFS.remove(path);
}
