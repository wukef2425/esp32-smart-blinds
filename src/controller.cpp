#include "event_log.h"
#include "controller.h"
#include <math.h>
#include "blinds.h"
#include "config.h"

namespace controller {
namespace {
bool closed = true;
}
void begin() {
    closed = true;
    blinds::setAngle(90);
    event_log::write("Auto: night=90, daytime close=%.1f C open=%.1f C; waiting for clock\n",
                     config::kHotTempC, config::kCoolTempC);
}
void update(const sensors::Reading& indoor, const weather::Reading& outdoor, time_t nowUtc) {
    if (nowUtc < config::kClockValidSince) return;
    const auto& solar = outdoor.daylight;
    const bool solarValid = solar.valid && solar.dayStartUtc <= nowUtc &&
        nowUtc < solar.nextDayUtc && solar.dayStartUtc < solar.sunriseUtc &&
        solar.sunriseUtc < solar.sunsetUtc && solar.sunsetUtc < solar.nextDayUtc;
    bool daytime;
    if (solarValid) daytime = nowUtc >= solar.sunriseUtc && nowUtc < solar.sunsetUtc;
    else {
        struct tm local;
        if (localtime_r(&nowUtc, &local) == nullptr) return;
        daytime = local.tm_hour >= config::kFallbackDayStartHour &&
                  local.tm_hour < config::kFallbackDayEndHour;
    }
    bool nextClosed = closed;
    if (!daytime) nextClosed = true;
    else {
        if (!indoor.valid || !isfinite(indoor.indoorTempC)) return;
        if (indoor.indoorTempC >= config::kHotTempC) nextClosed = true;
        else if (indoor.indoorTempC <= config::kCoolTempC) nextClosed = false;
    }
    if (nextClosed == closed) return;
    closed = nextClosed;
    const int angle = closed ? 90 : 0;
    blinds::setAngle(angle);
    event_log::write("Auto: indoor=%.2f C indoor_valid=%d daytime=%d source=%s -> %d degrees\n",
                     indoor.indoorTempC, indoor.valid, daytime,
                     solarValid ? "sunrise_sunset" : "local_hours", angle);
}
}
