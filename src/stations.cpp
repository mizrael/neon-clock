#include "stations.hpp"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <string.h>

static const char* PATH = "/stations.json";
static const char* TMP = "/stations.tmp";
static const int LEGACY_MAX = 8;

struct LegacyList {
  uint8_t count;
  Station items[LEGACY_MAX];
};

static void trimUtf8(char* s) {
  size_t n = strlen(s), i = n;
  while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) i--;
  if (i == 0) return;
  uint8_t lead = s[i - 1];
  size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
  if (n - (i - 1) < need) s[i - 1] = 0;
}

static void put(Station& s, const char* name, const char* url) {
  if (strlcpy(s.name, name, sizeof s.name) >= sizeof s.name) trimUtf8(s.name);
  strlcpy(s.url, url, sizeof s.url);
}

static bool save(const StationList& list) {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < list.count; i++) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = list.items[i].name;
    o["url"] = list.items[i].url;
  }
  File f = LittleFS.open(TMP, "w");
  if (!f) return false;
  size_t want = measureJson(d);
  bool ok = serializeJson(d, f) == want;
  f.close();
  File check = LittleFS.open(TMP, "r");
  ok = ok && check && check.size() == want;
  if (check) check.close();
  if (!ok) return LittleFS.remove(TMP), false;
  return LittleFS.rename(TMP, PATH);
}

static bool readFile(StationList& list) {
  File f = LittleFS.open(PATH, "r");
  if (!f) return false;
  JsonDocument d;
  DeserializationError err = deserializeJson(d, f);
  f.close();
  if (err || !d.is<JsonArray>()) return false;
  list.count = 0;
  for (JsonObject o : d.as<JsonArray>()) {
    const char* url = o["url"] | "";
    if (!*url || list.count >= MAX_STATIONS) continue;
    put(list.items[list.count++], o["name"] | url, url);
  }
  return true;
}

static bool readLegacy(StationList& list) {
  Preferences p;
  if (!p.begin("radio", true)) return false;
  LegacyList* old = new LegacyList;
  bool ok = p.isKey("list") && p.getBytes("list", old, sizeof *old) == sizeof *old && old->count <= LEGACY_MAX;
  p.end();
  if (ok) {
    list.count = old->count;
    memcpy(list.items, old->items, old->count * sizeof(Station));
  }
  delete old;
  return ok;
}

static void dropLegacy() {
  Preferences p;
  if (!p.begin("radio", false)) return;
  p.remove("list");
  p.end();
}

void loadStations(StationList& list) {
  if (LittleFS.exists(PATH) && readFile(list)) return;
  bool migrated = readLegacy(list);
  if (!migrated) {
    list.count = 2;
    put(list.items[0], "SomaFM Groove Salad", "http://ice1.somafm.com/groovesalad-128-mp3");
    put(list.items[1], "BBC World Service", "http://stream.live.vc.bbcmedia.co.uk/bbc_world_service");
  }
  if (save(list) && migrated) dropLegacy();
}

bool addStation(StationList& list, const char* name, const char* url) {
  if (list.count >= MAX_STATIONS) return false;
  put(list.items[list.count++], name, url);
  save(list);
  return true;
}

void removeStation(StationList& list, int index) {
  if (index < 0 || index >= list.count) return;
  memmove(&list.items[index], &list.items[index + 1], (list.count - index - 1) * sizeof(Station));
  list.count--;
  save(list);
}

static void shift(StationList& list, int from, int to) {
  Station moved = list.items[from];
  if (from < to) memmove(&list.items[from], &list.items[from + 1], (to - from) * sizeof(Station));
  else memmove(&list.items[to + 1], &list.items[to], (from - to) * sizeof(Station));
  list.items[to] = moved;
}

bool moveStation(StationList& list, int from, int to) {
  if (from < 0 || from >= list.count || to < 0 || to >= list.count) return false;
  if (from == to) return true;
  shift(list, from, to);
  if (save(list)) return true;
  shift(list, to, from);
  return false;
}
