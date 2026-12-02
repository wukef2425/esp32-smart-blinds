#include "display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <math.h>

#include "blinds.h"
#include "config.h"
#include "event_log.h"
#include "pins.h"

namespace display {

namespace {
constexpr int kScreenWidth = 128;
constexpr int kScreenHeight = 64;

Adafruit_SSD1306 oled(kScreenWidth, kScreenHeight, &SPI,
                      IoTPins::OLED_DC, IoTPins::OLED_RST, IoTPins::OLED_CS);
bool ready = false;

void lineAt(int y, const char* text) {
    oled.setCursor(0, y);
    oled.print(text);
}
}  // namespace

bool begin() {
    SPI.begin(IoTPins::SPI_SCK, IoTPins::SPI_MISO, IoTPins::SPI_MOSI, IoTPins::OLED_CS);
    ready = false;
    if (!oled.begin(SSD1306_SWITCHCAPVCC)) {
        event_log::write("OLED: initialization failed; continuing without display");
        return false;
    }
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextWrap(false);
    oled.setCursor(0, 0);
    oled.println("Smart Blinds");
    oled.display();
    ready = true;
    event_log::write("OLED: SPI initialized SCK=%d MOSI=%d CS=%d DC=%d RST=%d\n",
                     IoTPins::SPI_SCK, IoTPins::SPI_MOSI, IoTPins::OLED_CS,
                     IoTPins::OLED_DC, IoTPins::OLED_RST);
    return true;
}

void write(const String& line1,
           const String& line2,
           const String& line3,
           const String& line4) {
    if (!ready) return;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println(line1);
    if (line2.length()) oled.println(line2);
    if (line3.length()) oled.println(line3);
    if (line4.length()) oled.println(line4);
    oled.display();
}

void update(const sensors::Reading& indoor, const weather::Reading& outdoor,
            const controller::Status& status, int targetAngle, bool wifiConnected) {
    if (!ready) return;
    static bool first = true;
    static uint32_t lastRefreshMs = 0;
    static controller::Status previous;
    static int previousTarget = -1;
    static bool previousWifi = false;
    const uint32_t now = millis();
    const bool changed = first || targetAngle != previousTarget || wifiConnected != previousWifi ||
        status.clockReady != previous.clockReady || status.daytime != previous.daytime ||
        status.manual != previous.manual;
    if (!changed && now - lastRefreshMs < config::kDisplayIntervalMs) return;
    first = false;
    lastRefreshMs = now;
    previous = status;
    previousTarget = targetAngle;
    previousWifi = wifiConnected;

    // The built-in 6x8 font fits 21 ASCII characters per row on a 128x64 panel.
    char line[22];
    oled.clearDisplay();
    oled.setTextSize(1);
    const char* phase = !status.clockReady ? "WAIT" : (status.daytime ? "DAY" : "NIGHT");
    snprintf(line, sizeof(line), "%s %s WiFi:%s", status.manual ? "MANUAL" : "AUTO",
             phase, wifiConnected ? "OK" : "--");
    lineAt(0, line);
    const char* position = targetAngle == blinds::kOpenAngle ? "OPEN" :
        (targetAngle == blinds::kClosedAngle ? "CLOSED" : "PART");
    snprintf(line, sizeof(line), "Target:%s %d deg", position, targetAngle);
    lineAt(12, line);
    if (indoor.valid && isfinite(indoor.indoorTempC)) {
        snprintf(line, sizeof(line), "Indoor: %.1f C", indoor.indoorTempC);
        lineAt(24, line);
    } else lineAt(24, "Indoor: SENSOR ERROR");
    if (outdoor.valid && isfinite(outdoor.outdoorTempC))
        snprintf(line, sizeof(line), "Outdoor: %.1f C", outdoor.outdoorTempC);
    else snprintf(line, sizeof(line), "Outdoor: --");
    lineAt(36, line);
    const time_t utc = time(nullptr);
    struct tm local;
    if (!status.clockReady || localtime_r(&utc, &local) == nullptr ||
        strftime(line, sizeof(line), "Time: %H:%M:%S %Z", &local) == 0)
        snprintf(line, sizeof(line), "Time: syncing...");
    lineAt(48, line);
    oled.display();
}

}  // namespace display
