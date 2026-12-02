#include "buttons.h"

#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "button_input.h"
#include "config.h"
#include "controller.h"
#include "event_log.h"
#include "pins.h"

namespace buttons {
namespace {
QueueHandle_t events = nullptr;
std::atomic<uint32_t> droppedEvents{0};

void sample(void*) {
    Input input(config::kButtonDebounceMs, config::kButtonLongPressMs);
    input.begin(digitalRead(IoTPins::BUTTON_1) == LOW, millis());
    for (;;) {
        const Event event = input.update(digitalRead(IoTPins::BUTTON_1) == LOW, millis());
        if (event != Event::None && xQueueSend(events, &event, 0) != pdTRUE) ++droppedEvents;
        vTaskDelay(pdMS_TO_TICKS(config::kButtonSampleMs));
    }
}
}

bool begin() {
    pinMode(IoTPins::BUTTON_1, INPUT_PULLUP);
    events = xQueueCreate(16, sizeof(Event));
    if (events == nullptr) {
        event_log::write("Button: queue allocation failed; automatic control continues");
        return false;
    }
    if (xTaskCreate(sample, "button_sample", 2048, nullptr, 1, nullptr) != pdPASS) {
        vQueueDelete(events);
        events = nullptr;
        event_log::write("Button: sampling task failed; automatic control continues");
        return false;
    }
    event_log::write("Button: GPIO%d to GND; short=toggle MANUAL, hold=%lu ms for AUTO\n",
                     IoTPins::BUTTON_1, (unsigned long)config::kButtonLongPressMs);
    return true;
}

void poll() {
    if (events == nullptr) return;
    const uint32_t dropped = droppedEvents.exchange(0);
    if (dropped) event_log::write("Button: queue full, dropped=%lu\n", (unsigned long)dropped);
    Event event;
    while (xQueueReceive(events, &event, 0) == pdTRUE) {
        if (event == Event::ShortPress) controller::toggleManual();
        else if (event == Event::LongPress) controller::resumeAuto();
    }
}
}  // namespace buttons
