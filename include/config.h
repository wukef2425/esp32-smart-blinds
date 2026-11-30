#pragma once
#include <stdint.h>
#include <time.h>

namespace config {
constexpr int kI2cSdaPin = 21;
constexpr int kI2cSclPin = 22;
constexpr int kServoSignalPin = 13;
constexpr uint32_t kSensorIntervalMs = 1000;
constexpr uint32_t kSensorRetryMs = 10000;
constexpr char kFirmwareVersion[] = "daylight-22-25";
constexpr uint32_t kRunDurationMs = 72UL * 60UL * 60UL * 1000UL;
constexpr float kHotTempC = 25.0f;
constexpr float kCoolTempC = 22.0f;
constexpr time_t kClockValidSince = 1767225600;  // 2026-01-01 UTC
// Local timezone and fallback hours must match the installation coordinates.
constexpr char kTimezone[] = "PST8PDT,M3.2.0,M11.1.0";
constexpr int kFallbackDayStartHour = 7;
constexpr int kFallbackDayEndHour = 18;
constexpr uint32_t kWifiRetryMs = 10000;
constexpr uint32_t kTelemetryIntervalMs = 5UL * 60UL * 1000UL;
constexpr uint32_t kHttpTimeoutMs = 8000;

constexpr float kLatitude = 33.6846f;
constexpr float kLongitude = -117.8265f;
// Open-Meteo refreshes "current" data about every 15 min; 10 min is plenty.
constexpr uint32_t kWeatherIntervalMs = 10UL * 60UL * 1000UL;
}  // namespace config
