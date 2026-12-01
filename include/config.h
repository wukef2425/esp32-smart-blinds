#pragma once

#include <stdint.h>
#include <time.h>

namespace config {
// Firmware and hardware.
constexpr char kFirmwareVersion[] = "daylight-button-r7";
constexpr int kI2cSdaPin = 21;
constexpr int kI2cSclPin = 22;
constexpr int kServoSignalPin = 13;

// Local sampling and button input.
constexpr uint32_t kSensorIntervalMs = 1000;
constexpr uint32_t kSensorRetryMs = 10000;
constexpr uint32_t kDisplayIntervalMs = 1000;
constexpr uint32_t kButtonDebounceMs = 40;
constexpr uint32_t kButtonLongPressMs = 2000;
constexpr uint32_t kButtonSampleMs = 10;

// Automatic control.
constexpr float kHotTempC = 25.0f;
constexpr float kCoolTempC = 22.0f;

// Location, local time, and daylight fallback.
constexpr float kLatitude = 33.6846f;
constexpr float kLongitude = -117.8265f;
constexpr char kTimezone[] = "PST8PDT,M3.2.0,M11.1.0";
constexpr int kFallbackDayStartHour = 7;
constexpr int kFallbackDayEndHour = 18;
constexpr time_t kClockValidSince = 1767225600;  // 2026-01-01 UTC

// Network scheduling and reliability run.
constexpr uint32_t kWifiRetryMs = 10000;
constexpr uint32_t kTelemetryIntervalMs = 5UL * 60UL * 1000UL;
constexpr uint32_t kWeatherIntervalMs = 10UL * 60UL * 1000UL;
constexpr uint32_t kWeatherRetryMs = 60000;
constexpr uint32_t kWeatherMaxAgeMs = 2 * kWeatherIntervalMs;
constexpr uint32_t kHttpTimeoutMs = 8000;
constexpr uint32_t kRunDurationMs = 72UL * 60UL * 60UL * 1000UL;
}  // namespace config
