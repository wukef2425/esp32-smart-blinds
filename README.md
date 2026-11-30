# ESP32 Smart Blinds

A temperature-based smart blinds project built with ESP32, PlatformIO, and Arduino.

## Hardware

| Component | Connection / configuration |
| --- | --- |
| ESP32 DevKit | USB 5V power; PlatformIO board: `esp32dev` |
| BMP280 (I2C) | SDA → GPIO21, SCL → GPIO22, GND → GND; 3.3V power |
| SG90 servo | Signal → GPIO13; 5V supply; common ground with ESP32 |
| ThingSpeak | Planned upload interval: 5 minutes (`300000` ms) |
| Open-Meteo | Outdoor temperature and sunrise/sunset, refreshed every 10 minutes over verified HTTPS |

## Project Layout

- `src/main.cpp`: initialization and non-blocking scheduling.
- `sensors`: indoor temperature and pressure from BMP280.
- `weather`: Open-Meteo weather data and freshness checks.
- `blinds`: SG90 angle control.
- `wifi_manager`: Wi-Fi connection and reconnection.
- `telemetry`: ThingSpeak field mapping and uploads.
- `controller`: temperature rules, hysteresis, and fault handling.
- `include/config.h`: pins, intervals, and non-sensitive settings.

Module headers are in `include/`; implementations are in `src/`.

## Automatic Control

The controller uses indoor temperature and the local sunrise/sunset times supplied by
[Open-Meteo](https://open-meteo.com/en/docs), for the fixed coordinates in
`include/config.h`. The same rules apply year-round:

| Condition | Target |
| --- | --- |
| Startup, before the clock is synchronized | 90° (vertical/closed) |
| Before sunrise or at/after sunset | 90°, regardless of indoor temperature validity |
| Daytime, indoor temperature ≤22°C | 0° (horizontal/open) |
| Daytime, indoor temperature ≥25°C | 90° |
| Daytime, between 22°C and 25°C | Keep the current position |
| Daytime, invalid or nonfinite indoor temperature | Keep the current position |

At sunrise, a blind closed overnight stays closed until indoor temperature reaches
22°C or below; the middle temperature band always holds the previous position.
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
and whether the decision used API solar times or fallback local hours.

Weather success/error messages are printed to serial and saved to the rotating Flash
logs when the log filesystem is available. Successful responses log `sunrise_local`
and `sunset_local` with the date and UTC offset, plus `solar_current` (1 when the
cached schedule covers the current date). Send `D` over serial to export retained logs.
Weather refreshes every 10 minutes; after a failed temperature request it retries
every minute while Wi-Fi and the clock are ready. Indoor temperature is sampled
every second, and cloud uploads/run summaries are scheduled every 5 minutes.
The controller compares the clock against cached solar times each loop, independently
of weather refreshes; blocking network operations can delay a loop iteration.

## Build and Upload

Requires PlatformIO with the Arduino framework.

Dependencies are pinned in `platformio.ini`: Espressif32 6.9.0, Arduino-ESP32 2.0.17 (package `3.20017.241212+sha.dcc1105b`), BMP280 2.6.8, Unified Sensor 1.1.15, BusIO 1.17.4, ESP32Servo 1.1.2, and ArduinoJson 7.4.2.

```sh
pio run
pio run -t upload
pio device monitor
```

`include/secrets.example.h` defines the planned Wi-Fi and ThingSpeak credentials.

Serial speed: `115200`.
