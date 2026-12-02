#pragma once

namespace blinds {
constexpr int kClosedServoAngle = 76;
constexpr int kOpenServoAngle = 180;
constexpr int kClosedAngle = 0;
constexpr int kOpenAngle = 90;
constexpr int kMinRelativeAngle = 0;
constexpr int kMaxRelativeAngle = 90;
void begin();
// Verified on this installation: 0 = closed, 90 = open; linear interpolation between.
void setAngle(int angleDeg);
int targetAngle();
}
