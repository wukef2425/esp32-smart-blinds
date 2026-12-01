#pragma once

#include <time.h>

namespace weather {
struct DaylightSchedule {
    time_t dayStartUtc = 0;
    time_t sunriseUtc = 0;
    time_t sunsetUtc = 0;
    time_t nextDayUtc = 0;
    bool valid = false;
};
struct Reading {
    float outdoorTempC = 0.0f;
    bool valid = false;
    // Independent of temperature freshness; usable only within this local date.
    DaylightSchedule daylight;
};
void begin();
void fetch(Reading& reading);
}
