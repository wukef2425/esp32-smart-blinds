#include "blinds.h"

#include <ESP32Servo.h>

#include "config.h"

namespace blinds {
namespace {
Servo servo;
int target = kClosedAngle;
}

void begin() {
    servo.setPeriodHertz(50);
    servo.attach(config::kServoSignalPin, 600, 2400);
    setAngle(kClosedAngle);
}

void setAngle(int angleDeg) {
    const int relativeAngle = constrain(angleDeg, kMinRelativeAngle, kMaxRelativeAngle);
    target = relativeAngle;
    servo.write(map(relativeAngle, kMinRelativeAngle, kMaxRelativeAngle,
                    kClosedServoAngle, kOpenServoAngle));
}
int targetAngle() {
    return target;
}
}  // namespace blinds
