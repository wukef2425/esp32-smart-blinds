#include <cassert>
#include <cstdint>
#include <cstdio>
#include "button_input.h"

int main() {
    using buttons::Event;
    buttons::Input button(40, 2000);
    // Contact bounce produces one short event on a stable release.
    button.begin(false, 0);
    assert(button.update(true, 10) == Event::None);
    assert(button.update(false, 20) == Event::None);
    assert(button.update(true, 30) == Event::None);
    assert(button.update(true, 69) == Event::None);
    assert(button.update(true, 70) == Event::None);
    assert(button.update(false, 80) == Event::None);
    assert(button.update(true, 90) == Event::None);
    assert(button.update(false, 120) == Event::None);
    assert(button.update(false, 159) == Event::None);
    assert(button.update(false, 160) == Event::ShortPress);
    assert(button.update(false, 200) == Event::None);

    // Long press fires once while held; releasing it must not also toggle.
    button.begin(false, 1000);
    assert(button.update(true, 1100) == Event::None);
    assert(button.update(true, 1140) == Event::None);
    assert(button.update(true, 3099) == Event::None);
    assert(button.update(true, 3100) == Event::LongPress);
    assert(button.update(true, 4000) == Event::None);
    assert(button.update(false, 4050) == Event::None);
    assert(button.update(false, 4090) == Event::None);

    // Release debounce must not turn a 1999 ms hold into a long press.
    button.begin(false, 0);
    button.update(true, 100);
    button.update(true, 140);
    assert(button.update(false, 2099) == Event::None);
    assert(button.update(false, 2139) == Event::ShortPress);

    // A sampling gap still classifies a long release correctly.
    button.begin(false, 0);
    button.update(true, 100);
    button.update(true, 140);
    assert(button.update(false, 2200) == Event::None);
    assert(button.update(false, 2240) == Event::LongPress);

    // A button held at boot is ignored until it has been released.
    button.begin(true, 0);
    assert(button.update(true, 2500) == Event::None);
    assert(button.update(false, 2510) == Event::None);
    assert(button.update(false, 2550) == Event::None);
    button.update(true, 2600);
    button.update(true, 2640);
    button.update(false, 2700);
    assert(button.update(false, 2740) == Event::ShortPress);

    // Very brief contact changes cannot trigger a toggle.
    button.begin(false, 0);
    button.update(true, 10);
    button.update(false, 30);
    assert(button.update(false, 100) == Event::None);

    // Debounce and hold timing remain correct across millis() rollover.
    const uint32_t start = UINT32_MAX - 80;
    button.begin(false, start - 10);
    assert(button.update(true, start) == Event::None);
    assert(button.update(true, start + 40) == Event::None);
    assert(button.update(true, start + 1999) == Event::None);
    assert(button.update(true, start + 2000) == Event::LongPress);
    button.update(false, start + 2100);
    assert(button.update(false, start + 2140) == Event::None);
    std::puts("Button input scenarios passed");
}
