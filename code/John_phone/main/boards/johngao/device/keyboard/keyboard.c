#include "device/keyboard/keyboard.h"

#include "bus/signal/signal_bus.h"
#include "device/extender/gpba02b.h"

#include <esp_check.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "Gpba02bButtons"

#define BUTTON_UP_MASK (1U << kGpba02bPinBtnUp)
#define BUTTON_DOWN_MASK (1U << kGpba02bPinBtnDn)
#define BUTTON_POLL_PERIOD pdMS_TO_TICKS(10)
#define BUTTON_DEBOUNCE_US (30 * 1000)
#define BUTTON_HOLD_US (600 * 1000)

_Static_assert(BUTTON_POLL_PERIOD > 0, "Button polling period must span at least one tick");

static bool _button_update_sample(ButtonState* state, bool pressed, int64_t now_us, BtnAction* action) {
    if (state->sample_since_us < 0 || state->sample_pressed != pressed) {
        state->sample_pressed = pressed;
        state->sample_since_us = now_us;
    }
    if (now_us - state->sample_since_us < BUTTON_DEBOUNCE_US) {
        return false;
    }

    switch (state->phase) {
        case kButtonReleased:
            if (pressed) {
                state->phase = kButtonPressed;
                state->press_since_us = state->sample_since_us;
            }
            break;
        case kButtonPressed:
            if (!pressed) {
                state->phase = kButtonReleased;
                *action = state->sample_since_us - state->press_since_us >= BUTTON_HOLD_US ? kBtnHold : kBtnClick;
                return true;
            }
            if (now_us - state->press_since_us >= BUTTON_HOLD_US) {
                state->phase = kButtonHeld;
                *action = kBtnHold;
                return true;
            }
            break;
        case kButtonHeld:
        case kButtonWaitForRelease:
            if (!pressed) {
                state->phase = kButtonReleased;
            }
            break;
    }
    return false;
}

static void _button_publish_action(BtnId button, BtnAction action) {
    const ButtonEvent event = {.button = button, .action = action};
    const esp_err_t err = signal_publish_event(kSignalEventButton, &event, sizeof(event));
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Button %u action %u was not queued: %s", (unsigned)button, (unsigned)action, esp_err_to_name(err));
    }
}

static void _button_run_task(void* context) {
    Gpba02bButtons* self = context;
    TickType_t last_wake = xTaskGetTickCount();
    bool read_failed = false;

    for (;;) {
        uint8_t levels = 0;
        const esp_err_t err = gpba02b_read_port(self->extender, kGpba02bPortA, &levels);
        if (err == ESP_OK) {
            read_failed = false;
            const int64_t now_us = esp_timer_get_time();
            BtnAction action;
            if (_button_update_sample(&self->up, (levels & BUTTON_UP_MASK) == 0, now_us, &action)) {
                _button_publish_action(kBtnUp, action);
            }
            if (_button_update_sample(&self->down, (levels & BUTTON_DOWN_MASK) == 0, now_us, &action)) {
                _button_publish_action(kBtnDown, action);
            }
        } else {
            if (!read_failed) {
                ESP_LOGW(TAG, "Cannot read button levels: %s", esp_err_to_name(err));
                read_failed = true;
            }
            self->up = (ButtonState){.phase = kButtonWaitForRelease, .sample_since_us = -1};
            self->down = self->up;
        }

        if (xTaskDelayUntil(&last_wake, BUTTON_POLL_PERIOD) != pdTRUE) {
            last_wake = xTaskGetTickCount();
        }
    }
}

esp_err_t button_start_task(Gpba02bButtons* self, Gpba02b* extender) {
    ESP_RETURN_ON_FALSE(self && extender, ESP_ERR_INVALID_ARG, TAG, "Missing button peripheral or extender");
    ESP_RETURN_ON_FALSE(self->extender == NULL, ESP_ERR_INVALID_STATE, TAG, "Button task has already started");
    ESP_RETURN_ON_ERROR(gpba02b_set_gpio_mode(extender, kGpba02bPortA, BUTTON_UP_MASK | BUTTON_DOWN_MASK,
                                           kGpba02bGpioModeInputPullUp),
                        TAG, "Cannot configure button input pins");

    self->up = (ButtonState){.phase = kButtonReleased, .sample_since_us = -1};
    self->down = self->up;
    self->extender = extender;
    if (xTaskCreate(_button_run_task, "gpba_buttons", 3072, self, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        self->extender = NULL;
        ESP_LOGE(TAG, "Cannot start button task");
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
