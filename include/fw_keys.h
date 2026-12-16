#pragma once
#include <stdint.h>

struct FwKey {
  uint8_t id;
  uint8_t pub[65];
};

static const FwKey FW_KEYS[] = {
    {1, {}},
};
