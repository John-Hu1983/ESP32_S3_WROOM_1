#include "device/keyboard/keyboard.h"

#include "device/extender/gpba02b.h"

#include <esp_check.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "Gpba02bButtons"

constexpr uint8_t kButtonUpMask = 1U << kGpba02bPinBtnUp;
constexpr uint8_t kButtonDownMask = 1U << kGpba02bPinBtnDn;
constexpr TickType_t kButtonPollPeriod = pdMS_TO_TICKS(10);
constexpr int64_t kButtonDebounceUs = 30 * 1000;
constexpr int64_t kButtonHoldUs = 600 * 1000;
static_assert(kButtonPollPeriod > 0);

void Gpba02bButtons::_button_run_task(void* context) {
    static_cast<Gpba02bButtons*>(context)->button_poll_inputs();
}

void Gpba02bButtons::button_poll_inputs() {
    TickType_t last_wake = xTaskGetTickCount();
    bool read_failed = false;

    for (;;) {
        uint8_t levels = 0;
        const auto err = extender_->ReadPort(kGpba02bPortA, &levels);
        if (err == ESP_OK) {
            read_failed = false;
            const auto now_us = esp_timer_get_time();
            if (const auto action =
                    _button_update_sample(up_, (levels & kButtonUpMask) == 0, now_us)) {
                _button_publish_action(ButtonId::kUp, *action);
            }
            if (const auto action =
                    _button_update_sample(down_, (levels & kButtonDownMask) == 0, now_us)) {
                _button_publish_action(ButtonId::kDown, *action);
            }
        } else {
            if (!read_failed) {
                ESP_LOGW(TAG, "Cannot read button levels: %s", esp_err_to_name(err));
                read_failed = true;
            }
            up_ = ButtonState{.phase = ButtonPhase::kWaitForRelease};
            down_ = ButtonState{.phase = ButtonPhase::kWaitForRelease};
        }

        if (xTaskDelayUntil(&last_wake, kButtonPollPeriod) != pdTRUE) {
            last_wake = xTaskGetTickCount();
        }
    }
}

std::optional<ButtonAction> Gpba02bButtons::_button_update_sample(ButtonState& state, bool pressed,
                                                                  int64_t now_us) {
    if (state.sample_since_us < 0 || state.sample_pressed != pressed) {
        state.sample_pressed = pressed;
        state.sample_since_us = now_us;
    }
    if (now_us - state.sample_since_us < kButtonDebounceUs) {
        return std::nullopt;
    }

    switch (state.phase) {
        case ButtonPhase::kReleased:
            if (pressed) {
                state.phase = ButtonPhase::kPressed;
                state.press_since_us = state.sample_since_us;
            }
            break;
        case ButtonPhase::kPressed:
            if (!pressed) {
                state.phase = ButtonPhase::kReleased;
                return state.sample_since_us - state.press_since_us >= kButtonHoldUs
                           ? ButtonAction::kHold
                           : ButtonAction::kClick;
            }
            if (now_us - state.press_since_us >= kButtonHoldUs) {
                state.phase = ButtonPhase::kHeld;
                return ButtonAction::kHold;
            }
            break;
        case ButtonPhase::kHeld:
        case ButtonPhase::kWaitForRelease:
            if (!pressed) {
                state.phase = ButtonPhase::kReleased;
            }
            break;
    }
    return std::nullopt;
}

void Gpba02bButtons::_button_publish_action(ButtonId button, ButtonAction action) {
    const auto err = signal_publish_event(kButtonEventId, ButtonEvent{button, action});
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Button %u action %u was not queued: %s", static_cast<unsigned>(button),
                 static_cast<unsigned>(action), esp_err_to_name(err));
    }
}

esp_err_t Gpba02bButtons::button_start_task(Gpba02b& extender) {
    ESP_RETURN_ON_FALSE(extender_ == nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "Button task has already started");
    ESP_RETURN_ON_ERROR(extender.SetGpioMode(kGpba02bPortA, kButtonUpMask | kButtonDownMask,
                                             kGpba02bGpioModeInputPullUp),
                        TAG, "Cannot configure button input pins");

    extender_ = &extender;
    if (xTaskCreate(_button_run_task, "gpba_buttons", 3072, this, tskIDLE_PRIORITY + 1, nullptr) !=
        pdPASS) {
        extender_ = nullptr;
        ESP_LOGE(TAG, "Cannot start button task");
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
