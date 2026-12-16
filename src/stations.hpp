#pragma once

#include <stdint.h>

static const int MAX_STATIONS = 32;
static const int STATION_NAME_LEN = 48;
static const int STATION_URL_LEN = 192;

struct Station {
  char name[STATION_NAME_LEN];
  char url[STATION_URL_LEN];
};

struct StationList {
  uint8_t count = 0;
  Station items[MAX_STATIONS];
};

void loadStations(StationList& list);
bool addStation(StationList& list, const char* name, const char* url);
void removeStation(StationList& list, int index);
bool moveStation(StationList& list, int from, int to);
