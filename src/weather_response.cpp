#include "weather_response.h"

#include <math.h>

#include "config.h"

namespace weather {
void applyResponse(JsonVariantConst doc, Reading& reading) {
    const JsonVariantConst temperature = doc["current"]["temperature_2m"];
    reading.valid = temperature.is<float>() && isfinite(temperature.as<float>());
    if (reading.valid) reading.outdoorTempC = temperature.as<float>();

    const JsonVariantConst start = doc["daily"]["time"][0];
    const JsonVariantConst end = doc["daily"]["time"][1];
    const JsonVariantConst rise = doc["daily"]["sunrise"][0];
    const JsonVariantConst set = doc["daily"]["sunset"][0];
    if (!start.is<time_t>() || !end.is<time_t>() ||
        !rise.is<time_t>() || !set.is<time_t>()) return;

    DaylightSchedule schedule;
    schedule.dayStartUtc = start.as<time_t>();
    schedule.nextDayUtc = end.as<time_t>();
    schedule.sunriseUtc = rise.as<time_t>();
    schedule.sunsetUtc = set.as<time_t>();
    // Local calendar days may be 23 or 25 hours at DST transitions.
    if (schedule.dayStartUtc < config::kClockValidSince ||
        schedule.nextDayUtc <= schedule.dayStartUtc) return;
    const time_t duration = schedule.nextDayUtc - schedule.dayStartUtc;
    if (duration < 23 * 3600 || duration > 25 * 3600 ||
        schedule.sunriseUtc <= schedule.dayStartUtc ||
        schedule.sunsetUtc <= schedule.sunriseUtc ||
        schedule.sunsetUtc >= schedule.nextDayUtc) return;
    schedule.valid = true;
    reading.daylight = schedule;
}
}  // namespace weather_response
