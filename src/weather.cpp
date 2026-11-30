#include "weather.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "config.h"
#include "network_security.h"
#include "weather_response.h"
#include "event_log.h"

namespace weather {
namespace {
// Fixed location configured for this installation.
float latitude = config::kLatitude;
float longitude = config::kLongitude;

void formatLocalTime(time_t utc, char* buffer, size_t size) {
    struct tm local;
    if (utc < config::kClockValidSince || localtime_r(&utc, &local) == nullptr ||
        strftime(buffer, size, "%Y-%m-%dT%H:%M:%S%z", &local) == 0) {
        snprintf(buffer, size, "unavailable");
    }
}
}

void begin() {
    event_log::write("Weather: fixed location %.4f, %.4f\n", latitude, longitude);
}

void fetch(Reading& reading) {
    reading.valid = false;

    char url[256];
    snprintf(url, sizeof(url),
             "https://api.open-meteo.com/v1/forecast"
             "?latitude=%.4f&longitude=%.4f&current=temperature_2m"
             "&daily=sunrise,sunset&timezone=auto&timeformat=unixtime&forecast_days=2",
             latitude, longitude);

    WiFiClientSecure client;
    if (!network_security::configure(client)) {
        event_log::write("Weather: waiting for clock sync");
        return;
    }

    HTTPClient http;
    // getStream() bypasses chunk decoding; request an unchunked response.
    http.useHTTP10(true);
    http.setConnectTimeout(config::kHttpTimeoutMs);
    http.setTimeout(config::kHttpTimeoutMs);
    if (!http.begin(client, url)) {
        event_log::write("Weather: http.begin failed");
        return;
    }

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        event_log::write("Weather: HTTP %d\n", code);
        http.end();
        return;
    }

    // Keep temperature and two local dates, expressed as UTC epoch seconds.
    JsonDocument filter;
    filter["current"]["temperature_2m"] = true;
    filter["daily"]["time"] = true;
    filter["daily"]["sunrise"] = true;
    filter["daily"]["sunset"] = true;

    JsonDocument doc;
    const DeserializationError err =
        deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    http.end();

    if (err) {
        event_log::write("Weather: JSON error %s\n", err.c_str());
        return;
    }

    applyResponse(doc.as<JsonVariantConst>(), reading);
    char sunrise[32];
    char sunset[32];
    formatLocalTime(reading.daylight.sunriseUtc, sunrise, sizeof(sunrise));
    formatLocalTime(reading.daylight.sunsetUtc, sunset, sizeof(sunset));
    const time_t now = time(nullptr);
    const bool solarCurrent = reading.daylight.valid &&
        now >= reading.daylight.dayStartUtc && now < reading.daylight.nextDayUtc;
    event_log::write("Weather: outdoor=%.1f C valid=%d solar_cached=%d solar_current=%d sunrise_local=%s sunset_local=%s\n",
                     reading.outdoorTempC, reading.valid, reading.daylight.valid, solarCurrent,
                     sunrise, sunset);
}
}  // namespace weather
