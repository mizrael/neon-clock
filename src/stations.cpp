#include "stations.hpp"

#include <Preferences.h>
#include <string.h>

static void save(const StationList& list) {
  Preferences p;
  p.begin("radio", false);
  p.putBytes("list", &list, sizeof list);
  p.end();
}

static void put(Station& s, const char* name, const char* url) {
  strlcpy(s.name, name, sizeof s.name);
  strlcpy(s.url, url, sizeof s.url);
}

void loadStations(StationList& list) {
  Preferences p;
  p.begin("radio", false);
  bool ok = p.isKey("list") && p.getBytes("list", &list, sizeof list) == sizeof list && list.count <= MAX_STATIONS;
  p.end();
  if (ok) return;
  list.count = 2;
  put(list.items[0], "SomaFM Groove Salad", "http://ice1.somafm.com/groovesalad-128-mp3");
  put(list.items[1], "BBC World Service", "http://stream.live.vc.bbcmedia.co.uk/bbc_world_service");
  save(list);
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
