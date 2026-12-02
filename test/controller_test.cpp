#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <initializer_list>
#include <cstring>
#include "blinds.h"
#include "config.h"
#include "controller.h"

namespace {
int target = -1;
int moves = 0;
time_t at(int year, int month, int day, int hour, int minute = 0) {
    struct tm local = {};
    local.tm_year = year - 1900;
    local.tm_mon = month - 1;
    local.tm_mday = day;
    local.tm_hour = hour;
    local.tm_min = minute;
    local.tm_isdst = -1;
    return mktime(&local);
}
weather::Reading weatherForToday() {
    weather::Reading outdoor;
    outdoor.valid = true;
    outdoor.daylight.valid = true;
    outdoor.daylight.dayStartUtc = at(2026, 11, 29, 0);
    outdoor.daylight.sunriseUtc = at(2026, 11, 29, 6, 30);
    outdoor.daylight.sunsetUtc = at(2026, 11, 29, 16, 45);
    outdoor.daylight.nextDayUtc = at(2026, 11, 30, 0);
    return outdoor;
}
void update(float inside, time_t now, const weather::Reading& outdoor, bool valid = true) {
    sensors::Reading indoor;
    indoor.indoorTempC = inside;
    indoor.valid = valid;
    controller::update(indoor, outdoor, now);
}
}
namespace blinds {
void setAngle(int angle) { target = angle; ++moves; }
}
namespace event_log {
void write(const char*, ...) {}
}
int main() {
    static_assert(blinds::kClosedAngle == 0, "Verified closed endpoint is 0 degrees");
    static_assert(blinds::kOpenAngle == 90, "Verified open endpoint is 90 degrees");
    setenv("TZ", config::kTimezone, 1);
    tzset();
    auto outdoor = weatherForToday();
    const time_t noon = at(2026, 11, 29, 12);
    controller::begin();
    assert(target == 0);
    assert(!controller::status().clockReady);
    assert(std::strcmp(controller::status().reason, "clock_wait") == 0);
    update(20, 0, outdoor);
    assert(target == 0);  // No clock: startup stays closed.
    update(20, outdoor.daylight.sunriseUtc - 1, outdoor);
    assert(target == 0);
    assert(controller::status().clockReady && !controller::status().daytime);
    assert(controller::status().usingSolar);
    assert(std::strcmp(controller::status().reason, "night") == 0);
    update(22, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 90);  // Sunrise boundary is daytime.
    assert(controller::status().daytime && controller::status().usingSolar);
    assert(std::strcmp(controller::status().reason, "day_start") == 0);
    update(24, noon, outdoor);
    assert(target == 90);
    assert(std::strcmp(controller::status().reason, "hold") == 0);
    update(25, noon, outdoor);
    assert(target == 0);
    assert(std::strcmp(controller::status().reason, "hot") == 0);
    const int closedMoves = moves;
    update(23, noon, outdoor);
    update(25, noon, outdoor);
    assert(target == 0 && moves == closedMoves);
    update(22, noon, outdoor);
    assert(target == 90);
    update(20, outdoor.daylight.sunsetUtc - 1, outdoor);
    assert(target == 90);
    update(20, outdoor.daylight.sunsetUtc, outdoor);
    assert(target == 0);  // Sunset overrides a cool room.

    // Night closes even when the indoor sensor is broken.
    update(20, noon, outdoor);
    assert(target == 90);
    update(NAN, outdoor.daylight.sunsetUtc, outdoor, false);
    assert(target == 0);
    // In daylight, bad sensor readings hold position.
    const int beforeFaults = moves;
    update(20, noon, outdoor, false);
    assert(std::strcmp(controller::status().reason, "sensor_error") == 0);
    update(NAN, noon, outdoor);
    update(INFINITY, noon, outdoor);
    update(-INFINITY, noon, outdoor);
    assert(target == 0 && moves == beforeFaults);
    update(23, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 90);  // First valid daytime reading opens a comfortable room.
    update(22, noon, outdoor);
    assert(target == 90);

    // A failed/stale temperature request must not erase today's solar schedule.
    outdoor.valid = false;
    update(20, outdoor.daylight.sunsetUtc, outdoor);
    assert(target == 0);  // 16:45 sunset, earlier than fallback 18:00.
    update(20, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 90);  // 06:30 sunrise, earlier than fallback 07:00.

    // No schedule: use local fallback hours with exact boundaries.
    outdoor.daylight.valid = false;
    update(20, at(2026, 11, 29, 6, 59), outdoor);
    assert(target == 0);
    update(20, at(2026, 11, 29, 7), outdoor);
    assert(target == 90);
    assert(controller::status().daytime && !controller::status().usingSolar);
    update(20, at(2026, 11, 29, 18), outdoor);
    assert(target == 0);
    update(20, at(2026, 11, 29, 23), outdoor);
    assert(target == 0);

    // Yesterday's or tomorrow's schedule cannot govern the current local date.
    outdoor = weatherForToday();
    update(20, at(2026, 11, 30, 6, 45), outdoor);
    assert(target == 0);
    update(20, at(2026, 11, 28, 6, 45), outdoor);
    assert(target == 0);
    update(20, at(2026, 11, 30, 7), outdoor);
    assert(target == 90);
    // Reversed solar events are rejected in favor of fallback hours.
    outdoor.daylight.sunriseUtc = outdoor.daylight.sunsetUtc + 1;
    update(20, at(2026, 11, 29, 18), outdoor);
    assert(target == 0);

    // Fallback respects local timezone across both DST changes.
    outdoor.daylight.valid = false;
    for (int month : {3, 11}) {
        const int day = month == 3 ? 8 : 1;
        update(20, at(2026, month, day, 6, 59), outdoor);
        assert(target == 0);
        update(20, at(2026, month, day, 7), outdoor);
        assert(target == 90);
        update(20, at(2026, month, day, 18), outdoor);
        assert(target == 0);
    }
    update(20, noon, weatherForToday());
    assert(target == 90);
    controller::begin();
    update(23, noon, weatherForToday());
    assert(target == 90);  // A daytime restart resolves the initial position.

    // Reproduce warming a room-temperature sensor through the closing threshold.
    controller::begin();
    update(24.0f, noon, weatherForToday());
    assert(target == 90);
    const int openMoves = moves;
    update(24.99f, noon, weatherForToday());
    assert(target == 90 && moves == openMoves);
    update(25.0f, noon, weatherForToday());
    assert(target == 0 && moves == openMoves + 1);
    update(24.0f, noon, weatherForToday());
    assert(target == 0);  // Cooling into the band must not immediately reopen.
    update(22.0f, noon, weatherForToday());
    assert(target == 90);
    update(23.0f, weatherForToday().daylight.sunsetUtc, weatherForToday());
    assert(target == 0);
    update(23.0f, at(2026, 11, 30, 8), weatherForToday());
    assert(target == 90);  // Next daytime entry reopens even above 22 C.

    // A hot room stays closed on daytime entry; the hysteresis then applies.
    controller::begin();
    update(25.0f, noon, weatherForToday());
    assert(target == 0);
    update(24.0f, noon, weatherForToday());
    assert(target == 0);
    update(22.0f, noon, weatherForToday());
    assert(target == 90);

    // Invalid readings must not consume the initial daytime decision.
    controller::begin();
    update(NAN, noon, weatherForToday());
    assert(target == 0);
    update(23.0f, noon, weatherForToday());
    assert(target == 90);
    // Manual input works before clock sync, at night, and with invalid sensors.
    controller::begin();
    assert(!controller::status().manual && target == 0);
    controller::toggleManual();
    assert(controller::status().manual && target == 90);
    update(30, 0, outdoor);
    assert(controller::status().manual && target == 90);
    update(NAN, weatherForToday().daylight.sunsetUtc, weatherForToday(), false);
    assert(controller::status().manual && target == 90);
    update(30, noon, weatherForToday());
    assert(target == 90 && std::strcmp(controller::status().reason, "manual") == 0);
    controller::toggleManual();
    update(20, noon, weatherForToday());
    assert(controller::status().manual && target == 0);

    // Returning to automatic mode reevaluates the current daytime conditions.
    controller::resumeAuto();
    update(24, noon, weatherForToday());
    assert(!controller::status().manual && target == 90);
    update(26, noon, weatherForToday());
    assert(target == 0);
    controller::toggleManual();
    assert(target == 90);
    controller::resumeAuto();
    update(NAN, noon, weatherForToday());
    assert(!controller::status().manual && target == 90);
    update(24, noon, weatherForToday());
    assert(target == 90);

    // Returning to AUTO closes at night or while the clock is unavailable.
    controller::resumeAuto();
    update(24, 0, weatherForToday());
    assert(!controller::status().manual && target == 0);
    controller::toggleManual();
    update(24, weatherForToday().daylight.sunsetUtc, weatherForToday());
    assert(target == 90);
    controller::resumeAuto();
    update(24, weatherForToday().daylight.sunsetUtc, weatherForToday());
    assert(!controller::status().manual && target == 0);
    controller::toggleManual();
    controller::begin();
    assert(!controller::status().manual && target == 0);
    std::puts("Daylight controller scenarios passed");
}
