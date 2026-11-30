#include <cassert>
#include <cstdio>
#include "weather_response.h"

namespace {
void validResponse(JsonDocument& doc, long daySeconds = 86400) {
    doc.clear();
    doc["current"]["temperature_2m"] = 15.5;
    doc["daily"]["time"][0] = 1800000000;
    doc["daily"]["time"][1] = 1800000000 + daySeconds;
    doc["daily"]["sunrise"][0] = 1800025200;
    doc["daily"]["sunset"][0] = 1800061200;
}
void apply(const JsonDocument& doc, weather::Reading& reading) {
    weather::applyResponse(doc.as<JsonVariantConst>(), reading);
}
}
int main() {
    JsonDocument doc;
    weather::Reading reading;
    validResponse(doc);
    apply(doc, reading);
    assert(reading.valid && reading.outdoorTempC == 15.5f);
    assert(reading.daylight.valid && reading.daylight.sunriseUtc == 1800025200);
    const time_t cachedSunset = reading.daylight.sunsetUtc;

    // Missing/null/nonnumeric temperature does not discard usable solar times.
    for (int variant = 0; variant < 3; ++variant) {
        validResponse(doc);
        if (variant == 0) doc["current"].remove("temperature_2m");
        if (variant == 1) doc["current"]["temperature_2m"] = nullptr;
        if (variant == 2) doc["current"]["temperature_2m"] = "15.5";
        apply(doc, reading);
        assert(!reading.valid && reading.daylight.valid);
    }
    // Broken solar data never replaces the previous validated schedule.
    for (int variant = 0; variant < 7; ++variant) {
        validResponse(doc);
        if (variant == 0) doc["daily"].remove("sunrise");
        if (variant == 1) doc["daily"]["sunrise"][0] = nullptr;
        if (variant == 2) doc["daily"]["sunset"][0] = 1800020000;
        if (variant == 3) doc["daily"]["time"][1] = 1800000001;
        if (variant == 4) doc["daily"]["time"][0] = 0;
        if (variant == 5) doc["daily"]["sunset"][0] = "1800061200";
        if (variant == 6) doc["daily"]["sunset"][0] = 1800090000;
        apply(doc, reading);
        assert(reading.valid && reading.daylight.sunsetUtc == cachedSunset);
    }
    // A first malformed response leaves solar data unavailable for fallback.
    weather::Reading empty;
    apply(doc, empty);
    assert(!empty.daylight.valid);
    for (long duration : {23L * 3600, 25L * 3600}) {
        validResponse(doc, duration);
        apply(doc, reading);
        assert(reading.daylight.nextDayUtc - reading.daylight.dayStartUtc == duration);
    }
    // Exercise decoding a JSON response with numeric Unix timestamps.
    assert(!deserializeJson(doc, R"({"current":{"temperature_2m":18},"daily":{"time":[1800000000,1800086400],"sunrise":[1800025200,1800111600],"sunset":[1800061200,1800147600]}})"));
    apply(doc, reading);
    assert(reading.valid && reading.outdoorTempC == 18 && reading.daylight.valid);
    doc.clear();
    apply(doc, reading);
    assert(!reading.valid && reading.daylight.valid);
    std::puts("Weather response scenarios passed");
}
