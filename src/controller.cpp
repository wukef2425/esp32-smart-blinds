#include "controller.h"

#include <math.h>

#include "blinds.h"
#include "config.h"
#include "event_log.h"

namespace controller {
namespace {
bool closed = true;
bool daytimeInitialized = false;
bool manual = false;
Status currentStatus;
}

void begin() {
    closed = true;
    daytimeInitialized = false;
    manual = false;
    currentStatus = Status{};
    blinds::setAngle(blinds::kClosedAngle);
    event_log::write("Auto: closed=%d open=%d; night=closed, day entry below %.1f C=open; then close=%.1f C open=%.1f C; waiting for clock\n",
                     blinds::kClosedAngle, blinds::kOpenAngle,
                     config::kHotTempC, config::kHotTempC, config::kCoolTempC);
}

void update(const sensors::Reading& indoor, const weather::Reading& outdoor, time_t nowUtc) {
    if (nowUtc < config::kClockValidSince) {
        currentStatus = Status{};
        if (manual) currentStatus.reason = "manual";
        else if (!closed) {
            closed = true;
            blinds::setAngle(blinds::kClosedAngle);
            event_log::write("Auto: waiting for clock -> closed=%d\n", blinds::kClosedAngle);
        }
        return;
    }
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
    currentStatus.clockReady = true;
    currentStatus.daytime = daytime;
    currentStatus.usingSolar = solarValid;
    if (manual) {
        currentStatus.reason = "manual";
        return;
    }
    bool nextClosed = closed;
    const char* reason = "hold";
    if (!daytime) {
        nextClosed = true;
        daytimeInitialized = false;
        reason = "night";
    } else {
        if (!indoor.valid || !isfinite(indoor.indoorTempC)) {
            currentStatus.reason = "sensor_error";
            return;
        }
        if (!daytimeInitialized) {
            // Resolve the initial daytime position instead of holding overnight
            // closure indefinitely when room temperature stays in the band.
            nextClosed = indoor.indoorTempC >= config::kHotTempC;
            daytimeInitialized = true;
            reason = "day_start";
        } else if (indoor.indoorTempC >= config::kHotTempC) {
            nextClosed = true;
            reason = "hot";
        } else if (indoor.indoorTempC <= config::kCoolTempC) {
            nextClosed = false;
            reason = "cool";
        }
    }
    currentStatus.reason = reason;
    if (nextClosed == closed) return;
    closed = nextClosed;
    const int angle = closed ? blinds::kClosedAngle : blinds::kOpenAngle;
    blinds::setAngle(angle);
    event_log::write("Auto: indoor=%.2f C indoor_valid=%d daytime=%d source=%s reason=%s state=%s -> %d degrees\n",
                     indoor.indoorTempC, indoor.valid, daytime,
                     solarValid ? "sunrise_sunset" : "local_hours", reason,
                     closed ? "closed" : "open", angle);
}

void toggleManual() {
    manual = true;
    currentStatus.reason = "manual";
    closed = !closed;
    const int angle = closed ? blinds::kClosedAngle : blinds::kOpenAngle;
    blinds::setAngle(angle);
    event_log::write("Button: mode=MANUAL state=%s target=%d\n", closed ? "closed" : "open", angle);
}

void resumeAuto() {
    manual = false;
    currentStatus.reason = "auto_resume";
    daytimeInitialized = false;
    event_log::write("Button: mode=AUTO; reevaluating current conditions");
}

Status status() {
    Status result = currentStatus;
    result.manual = manual;
    return result;
}
}  // namespace controller
