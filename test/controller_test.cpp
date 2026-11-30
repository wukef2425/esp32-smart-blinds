#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <initializer_list>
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
    setenv("TZ", config::kTimezone, 1);
    tzset();
    auto outdoor = weatherForToday();
    const time_t noon = at(2026, 11, 29, 12);
    controller::begin();
    assert(target == 90);
    update(20, 0, outdoor);
    assert(target == 90);  // No clock: startup stays closed.
    update(20, outdoor.daylight.sunriseUtc - 1, outdoor);
    assert(target == 90);
    update(22, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 0);  // Sunrise boundary is daytime.
    update(24, noon, outdoor);
    assert(target == 0);
    update(25, noon, outdoor);
    assert(target == 90);
    const int closedMoves = moves;
    update(23, noon, outdoor);
    update(25, noon, outdoor);
    assert(target == 90 && moves == closedMoves);
    update(22, noon, outdoor);
    assert(target == 0);
    update(20, outdoor.daylight.sunsetUtc - 1, outdoor);
    assert(target == 0);
    update(20, outdoor.daylight.sunsetUtc, outdoor);
    assert(target == 90);  // Sunset overrides a cool room.

    // Night closes even when the indoor sensor is broken.
    update(20, noon, outdoor);
    assert(target == 0);
    update(NAN, outdoor.daylight.sunsetUtc, outdoor, false);
    assert(target == 90);
    // In daylight, bad sensor readings hold position.
    const int beforeFaults = moves;
    update(20, noon, outdoor, false);
    update(NAN, noon, outdoor);
    update(INFINITY, noon, outdoor);
    update(-INFINITY, noon, outdoor);
    assert(target == 90 && moves == beforeFaults);
    update(23, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 90);  // The band does not force opening at sunrise.
    update(22, noon, outdoor);
    assert(target == 0);

    // A failed/stale temperature request must not erase today's solar schedule.
    outdoor.valid = false;
    update(20, outdoor.daylight.sunsetUtc, outdoor);
    assert(target == 90);  // 16:45 sunset, earlier than fallback 18:00.
    update(20, outdoor.daylight.sunriseUtc, outdoor);
    assert(target == 0);  // 06:30 sunrise, earlier than fallback 07:00.

    // No schedule: use local fallback hours with exact boundaries.
    outdoor.daylight.valid = false;
    update(20, at(2026, 11, 29, 6, 59), outdoor);
    assert(target == 90);
    update(20, at(2026, 11, 29, 7), outdoor);
    assert(target == 0);
    update(20, at(2026, 11, 29, 18), outdoor);
    assert(target == 90);
    update(20, at(2026, 11, 29, 23), outdoor);
    assert(target == 90);

    // Yesterday's or tomorrow's schedule cannot govern the current local date.
    outdoor = weatherForToday();
    update(20, at(2026, 11, 30, 6, 45), outdoor);
    assert(target == 90);
    update(20, at(2026, 11, 28, 6, 45), outdoor);
    assert(target == 90);
    update(20, at(2026, 11, 30, 7), outdoor);
    assert(target == 0);
    // Reversed solar events are rejected in favor of fallback hours.
    outdoor.daylight.sunriseUtc = outdoor.daylight.sunsetUtc + 1;
    update(20, at(2026, 11, 29, 18), outdoor);
    assert(target == 90);

    // Fallback respects local timezone across both DST changes.
    outdoor.daylight.valid = false;
    for (int month : {3, 11}) {
        const int day = month == 3 ? 8 : 1;
        update(20, at(2026, month, day, 6, 59), outdoor);
        assert(target == 90);
        update(20, at(2026, month, day, 7), outdoor);
        assert(target == 0);
        update(20, at(2026, month, day, 18), outdoor);
        assert(target == 90);
    }
    update(20, noon, weatherForToday());
    assert(target == 0);
    controller::begin();
    update(23, noon, weatherForToday());
    assert(target == 90);  // Reinitialization resets position and hysteresis.
    std::puts("Daylight controller scenarios passed");
}
