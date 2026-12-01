# ESP32 Smart Blinds

A temperature-based smart blinds project built with ESP32, PlatformIO, and Arduino.

## Hardware

| Component | Connection / configuration |
| --- | --- |
| ESP32 DevKit | USB 5V power; PlatformIO board: `esp32dev` |
| BMP280 (I2C) | SDA → GPIO21, SCL → GPIO22, GND → GND; 3.3V power |
| Button 1 | GPIO32 ↔ normally-open pushbutton ↔ GND; internal pull-up enabled |
| SG90 servo | Signal → GPIO13; 5V supply; common ground with ESP32 |
| SSD1306 128×64 SPI OLED | SCK → GPIO18, MOSI → GPIO23, CS → GPIO5, DC → GPIO16, RST → GPIO17; power per the original module wiring, common ground |
| ThingSpeak | Upload interval: 5 minutes (`300000` ms) |
| Open-Meteo | Outdoor temperature and sunrise/sunset, refreshed every 10 minutes over verified HTTPS |

## Project Layout

- `src/main.cpp`: startup and periodic sensor/weather/upload scheduling.
- `sensors`: indoor temperature and pressure from BMP280.
- `weather`: Open-Meteo weather data and freshness checks.
- `blinds`: SG90 angle control.
- `wifi_manager`: Wi-Fi connection and reconnection.
- `telemetry`: ThingSpeak field mapping and uploads.
- `controller`: temperature rules, hysteresis, and fault handling.
- `display`: SPI OLED live status and temperature readings.
- `buttons`: debounced short/long press input and queued events.
- `event_log`: serial output and rotating Flash logs.
- `include/config.h`: pins, intervals, and non-sensitive settings.

Module headers are in `include/`; implementations are in `src/`.

## Automatic Control

The controller uses indoor temperature and the local sunrise/sunset times supplied by
[Open-Meteo](https://open-meteo.com/en/docs), for the fixed coordinates in
`include/config.h`. The same rules apply year-round:

| Condition | Target |
| --- | --- |
| Startup, before the clock is synchronized | 0° (closed) |
| Before sunrise or at/after sunset | 0° (closed), regardless of indoor temperature validity |
| First valid daytime reading, including a daytime restart | Below 25°C: 90° (open); otherwise: 0° (closed) |
| Daytime, indoor temperature ≤22°C | 90° (open) |
| Daytime, indoor temperature ≥25°C | 0° (closed) |
| Daytime, between 22°C and 25°C | Keep the current position |
| Daytime, invalid or nonfinite indoor temperature | Keep the current position |

On first entering daytime, a valid indoor reading below 25°C opens the blind, so an
overnight closure does not persist indefinitely in a comfortable 22–25°C room.
After this initial decision, the middle temperature band holds the previous position;
after a heat-triggered closure, cooling to 22°C or below is required to reopen.
Invalid daytime readings defer the initial decision until a valid reading is available.
The installation's verified endpoints are 0° closed and 90° open, corresponding to
servo outputs of 76° and 180°. The endpoint constants are in `include/blinds.h`.
Only target changes send servo commands. Outdoor temperature remains available for
telemetry and does not change these thresholds.

Solar times use UTC Unix timestamps and local calendar-day boundaries from the API.
A validated schedule is cached in RAM for its local date, independently of outdoor
temperature freshness. A failed request does not erase it. At the next local midnight,
an expired schedule is ignored. If no schedule covers the current date, the fallback
is 07:00–18:00 local time as daytime; these fixed hours are an approximation, so they
can differ from actual sunrise and sunset. Before clock sync the startup target is held.
A reboot clears the solar cache. Outdoor temperature is invalidated on failed requests
or after more than 20 minutes without a successful refresh.

The coordinates default to Irvine, California. The fallback timezone is configured as
US Pacific time with daylight saving rules (`PST8PDT,M3.2.0,M11.1.0`). Update both
coordinates and timezone when installing elsewhere. Thresholds and fallback hours are
also configured in `include/config.h`. HTTPS certificate verification remains enabled.
Serial input cannot set the blind angle. Movement logs identify daytime/nighttime
and whether the decision used API solar times or fallback local hours. Movement reasons
are `day_start`, `hot`, `cool`, and `night`.

Weather success/error messages are printed to serial and saved to the rotating Flash
logs when the log filesystem is available. Successful responses log `sunrise_local`
and `sunset_local` with the date and UTC offset, plus `solar_current` (1 when the
cached schedule covers the current date). Send `D` over serial to export retained logs.
Weather refreshes every 10 minutes; after a failed temperature request it retries
every minute while Wi-Fi and the clock are ready. Indoor temperature is sampled
every second, and cloud uploads/run summaries are scheduled every 5 minutes.
The controller compares the clock against cached solar times each loop, independently
of weather refreshes; blocking network operations can delay a loop iteration.

## Button Control

Use the kit's `BUTTON_1` on GPIO32, or connect a normally-open momentary switch
between GPIO32 and GND. Firmware enables the ESP32 internal pull-up. This is a
separate button from RESET; GPIO33 (`BUTTON_2`) is unused.

- Short press and release: toggle 90° open / 0° closed and enter MANUAL mode.
- Hold for about 2 seconds: return to AUTO and reevaluate current conditions.
  Releasing a long press does not trigger another toggle.
- MANUAL holds the selected position through temperature/day/night changes,
  Wi-Fi loss, missing clock sync, or invalid indoor readings.
- Returning to AUTO uses the first-daytime rule again: below 25°C opens, at or
  above 25°C closes; nighttime or an unsynchronized clock closes. Invalid daytime
  sensor readings hold position until a valid reading is available.
- RESET/reboot restores AUTO with an initial closed target; manual mode is not saved.

The button is debounced for 40 ms and sampled every 10 ms on a separate task.
Up to 16 events can be queued while network requests block the main loop; the main
loop applies them before/after requests. Actions and OLED updates can therefore be
delayed by a slow request, although the sampling task continues to capture presses.
If the queue fills, dropped events are reported in the log. A button held during boot
must be released before it is armed. Logs report MANUAL/AUTO changes and target angles.

## OLED Status

Firmware `daylight-button-r7` uses the original SPI SSD1306 display. This is the
SPI module from the initial project, not a four-pin I2C OLED. Keep the original
power connection and use the signal pins listed above; MISO is not needed by the display.
All text uses the default size-1 ASCII font. The five lines are, for example:

```text
MANUAL DAY WiFi:OK
Target:OPEN 90 deg
Indoor: 24.2 C
Outdoor: 17.8 C
Time: 10:30:12 PST
```

Readings and time normally refresh once per second. Changes in target, AUTO/MANUAL,
day/night, clock readiness, or Wi-Fi status refresh when processed by the main loop.
Slow network requests can pause both sensor polling and screen updates.
`Target` is the commanded angle, not measured servo position. Invalid indoor readings
show `SENSOR ERROR`; unavailable outdoor readings show `--`; before time sync the
screen shows `WAIT` and `Time: syncing...`. A screen initialization failure is logged
and control continues. Cloud upload results remain available in the serial/Flash logs.

## Build and Upload

Requires PlatformIO with the Arduino framework.

Dependencies are pinned in `platformio.ini`: Espressif32 6.9.0, Arduino-ESP32 2.0.17 (package `3.20017.241212+sha.dcc1105b`), BMP280 2.6.8, Unified Sensor 1.1.15, BusIO 1.17.4, ESP32Servo 1.1.2, and ArduinoJson 7.4.2.

For a fresh checkout, copy `include/secrets.example.h` to `include/secrets.h` and fill
in the Wi-Fi and ThingSpeak credentials before building. The local credentials file
is ignored by Git. Serial speed is `115200`.

```sh
pio run
pio run -t upload
pio device monitor
```

Automated checks and host test commands are documented in [test/README.md](test/README.md).

## Dashboard

[Open the live dashboard](https://esp32-blinds-dashboard.esp32-blinds-dashboard.workers.dev/)
to view the uploaded readings and target angle. Its Worker source and static assets
are in `dashboard/`. The display on the device is independent of this website;
cloud data updates only when an upload succeeds.
