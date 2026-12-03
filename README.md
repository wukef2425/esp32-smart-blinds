# ESP32 Smart Blinds

ESP32 blinds with temperature/daylight automation, physical manual control, an OLED,
and cloud monitoring through ThingSpeak and a Cloudflare dashboard.

## Demo

### Hardware

![Smart blinds hardware demo](docs/images/breadboard.GIF)

### Cloud Dashboard

![Cloud dashboard demo](docs/images/dashboard.GIF)

## Hardware and Bill of Materials

| Component | Qty | Wiring / specification |
| --- | --- | --- |
| ESP32 DevKit | 1 | `esp32dev`; USB 5V |
| BMP280 | 1 | 3.3V; SDA → GPIO21, SCL → GPIO22 |
| SG90 servo | 1 | 5V; signal → GPIO13; common ground with ESP32 |
| SSD1306 OLED | 1 | 128×64 SPI; SCK18, MOSI23, CS5, DC16, RST17; supply per module rating |
| Momentary button | 1 | GPIO32 → normally-open switch → GND; internal pull-up |
| Breadboard and jumper wires | 1 set | Common ground for all modules |
| USB data cable and 5V supply | 1 set | Sized for ESP32 and servo load |
| Blind mechanism and linkage | 1 | Calibrate endpoints before attaching |

Purchase costs are not recorded. Servo endpoints are configured in `include/blinds.h`:
0° closed / 90° open map to servo outputs of 76° / 180° for this installation.

## Setup and Run

Install PlatformIO; platform and library versions are specified in `platformio.ini`.

```sh
git clone https://github.com/wukef2425/esp32-smart-blinds.git
cd esp32-smart-blinds
cp include/secrets.example.h include/secrets.h
```

1. Fill `include/secrets.h` with 2.4 GHz Wi-Fi credentials, ThingSpeak channel ID,
   and Write API Key. This file is ignored by Git.
2. Configure ThingSpeak fields: 1 = indoor temperature (°C), 2 = pressure (hPa),
   3 = Wi-Fi RSSI (dBm). Target angle and diagnostics are uploaded in `status`.
3. Set location/timezone in `include/config.h` (default: Irvine, US Pacific),
   wire the hardware, and connect USB.

```sh
pio run
pio run -t upload
pio device monitor
```

Serial speed is 115200. Check sensor detection, Wi-Fi connection, clock sync,
and `accepted=1` after an upload. If prompted that Flash logs are unavailable,
send uppercase `F` to format the log partition, then restart.

## Control and Monitoring

These rules apply in AUTO:

| Condition | Target |
| --- | --- |
| Startup before clock sync | Closed |
| Before sunrise or at/after sunset | Closed |
| First valid daytime reading or return to AUTO during daytime | Below 25°C: open; otherwise closed |
| Subsequent daytime readings | ≤22°C: open; ≥25°C: closed; between: hold |
| Invalid daytime sensor reading | Hold position |

- **Short press:** toggle open/closed and enter MANUAL; hold that position until AUTO or reboot.
- **Hold about 2 seconds:** return to AUTO. Reboot also restores AUTO, initially closed.
- **Daylight:** Open-Meteo sunrise/sunset is cached for the current date; otherwise
  use 07:00–18:00 local time. Reboot clears the cache. Outdoor temperature is monitoring only.
- **Timing:** sensor/OLED updates every second, weather every 10 minutes
  (failed requests retry every minute), telemetry every 5 minutes.
- **OLED:** shows mode, day/night, Wi-Fi, target, temperatures, and time.
  Target is commanded position; there is no position feedback.

## Dashboard

[Live dashboard](https://esp32-blinds-dashboard.esp32-blinds-dashboard.workers.dev/)
— publicly readable telemetry, with no remote actuator control.

For a local dashboard, install Node.js 22. Set `THINGSPEAK_CHANNEL_ID` in
`dashboard/wrangler.json` and create Git-ignored `dashboard/.dev.vars` containing
`THINGSPEAK_READ_API_KEY=your_read_key`.

```sh
cd dashboard
npm ci
npm run dev
```

Open the URL printed by Wrangler. The Read API Key stays in the Worker.

## Architecture Decision Records

Status: accepted.

| ID | Decision and reason | Tradeoff |
| --- | --- | --- |
| ADR-001 | Control locally; cloud is monitoring only, allowing operation during outages. | Blocking HTTPS requests can delay control and display updates. |
| ADR-002 | Use 22/25°C hysteresis to reduce repeated movement. | Temperatures between thresholds hold position. |
| ADR-003 | Verify HTTPS certificates for weather and telemetry. | Requires clock sync and maintenance of the [CA bundle](data/cert/README.md). |

## Test Plan

Run [host tests](test/README.md) and `pio run`. On hardware, record pass/fail:

| Test | Expected result |
| --- | --- |
| AUTO during daytime: warm to ≥25°C, then cool to ≤22°C | Close, then open. |
| Short press, then hold about 2 s | Enter MANUAL, then return to AUTO. |
| Wait for an upload | Serial shows `accepted=1`; ThingSpeak/dashboard readings agree. |
| Disconnect Wi-Fi after clock sync, then reconnect | Local control continues after pending requests; scheduled uploads resume. |
| Boot without BMP280 | Sensor error; manual control still works. |
| Run for 72 hours and export logs | Review resets, upload gaps, sensor errors, and observed movement. |

## Runbook

- **Logs:** open `pio device monitor`, send `D`, and save output.
- **No telemetry:** check power → Wi-Fi → clock sync → ThingSpeak Write API Key → HTTP/TLS logs.
- **Dashboard error:** check Worker channel ID and Read API Key.
- **Sensor error:** power off; check 3.3V, ground, SDA21/SCL22; reconnect and restart.
- **Wrong movement:** check mode, temperature, clock, and servo endpoints; short press for MANUAL.
- **Servo jam:** disconnect servo power and inspect the mechanism.
- **Recovery:** verify manual movement, hold to return to AUTO, and confirm one upload.

## Source Map and Limitations

Firmware is in `src/`, headers/configuration in `include/`, dashboard in `dashboard/`,
and host tests in `test/`. `src/main.cpp` schedules sensors, weather, control, and uploads.

The prototype has no servo feedback/jam detection or offline upload backfill.
Networking can block the main loop. Future work: separate networking from control,
add position feedback, and protect firmware credentials with secure boot/flash encryption.
