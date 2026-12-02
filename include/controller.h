#pragma once

#include "sensors.h"
#include "weather.h"

namespace controller {
struct Status {
    bool manual = false;
    bool clockReady = false;
    bool daytime = false;
    bool usingSolar = false;
    const char* reason = "clock_wait";
};
void begin();
void update(const sensors::Reading& indoor, const weather::Reading& outdoor, time_t nowUtc);
void toggleManual();
void resumeAuto();
Status status();
}
