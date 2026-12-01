#pragma once

#include <ArduinoJson.h>
#include "weather.h"

namespace weather {
// Update temperature and replace the cached solar schedule only when valid.
void applyResponse(JsonVariantConst doc, Reading& reading);
}
