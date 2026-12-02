#pragma once

#include <stdint.h>

namespace buttons {
enum class Event { None, ShortPress, LongPress };

// Pure input state machine; independent of GPIO and the task scheduler.
class Input {
public:
    Input(uint32_t debounceMs, uint32_t longPressMs)
        : debounceMs_(debounceMs), longPressMs_(longPressMs) {}

    void begin(bool pressed, uint32_t now) {
        raw_ = stable_ = pressed;
        rawChangedMs_ = pressedMs_ = now;
        longSent_ = false;
        armed_ = !pressed;  // A button held during boot must be released first.
    }

    Event update(bool pressed, uint32_t now) {
        if (pressed != raw_) {
            raw_ = pressed;
            rawChangedMs_ = now;
        }
        if (stable_ != raw_ && now - rawChangedMs_ >= debounceMs_) {
            stable_ = raw_;
            if (stable_) {
                pressedMs_ = rawChangedMs_;
                longSent_ = false;
            } else {
                if (!armed_) {
                    armed_ = true;
                    return Event::None;
                }
                if (!longSent_) {
                    longSent_ = true;
                    return rawChangedMs_ - pressedMs_ >= longPressMs_
                        ? Event::LongPress : Event::ShortPress;
                }
            }
        }
        if (armed_ && stable_ && raw_ && !longSent_ && now - pressedMs_ >= longPressMs_) {
            longSent_ = true;
            return Event::LongPress;
        }
        return Event::None;
    }

private:
    uint32_t debounceMs_;
    uint32_t longPressMs_;
    uint32_t rawChangedMs_ = 0;
    uint32_t pressedMs_ = 0;
    bool raw_ = false;
    bool stable_ = false;
    bool longSent_ = false;
    bool armed_ = false;
};
}
