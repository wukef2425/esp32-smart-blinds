#pragma once

#include <stdint.h>

namespace IoTPins {
// Active-low button: connect to GND; firmware enables the internal pull-up.
constexpr uint8_t BUTTON_1 = 32;

// SSD1306 display on the ESP32 VSPI bus. The display does not use MISO.
constexpr uint8_t SPI_SCK = 18;
constexpr uint8_t SPI_MISO = 19;
constexpr uint8_t SPI_MOSI = 23;
constexpr uint8_t OLED_CS = 5;
constexpr uint8_t OLED_DC = 16;
constexpr uint8_t OLED_RST = 17;
}  // namespace IoTPins
