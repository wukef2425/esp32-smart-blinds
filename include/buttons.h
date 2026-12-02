#pragma once

namespace buttons {
bool begin();
// Apply queued events on the main loop; controller/servo/log access stays on one task.
void poll();
}
