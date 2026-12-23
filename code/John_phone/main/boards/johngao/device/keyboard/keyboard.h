#ifndef JOHNGAO_KEYBOARD_H_
#define JOHNGAO_KEYBOARD_H_

#include "bus/signal/signal_bus.h"

#include <esp_err.h>
#include <stdint.h>
#include <optional>

enum class ButtonId : uint8_t {
    kUp,
    kDown,
};

enum class ButtonAction : uint8_t {
    kClick,
    kHold,
};

struct ButtonEvent {
    ButtonId button;
    ButtonAction action;
};

inline constexpr SignalEventId kButtonEventId = 0;

class Gpba02b;

class Gpba02bButtons {
private:
    enum class ButtonPhase : uint8_t {
        kReleased,
        kPressed,
        kHeld,
        kWaitForRelease,
    };

    struct ButtonState {
        ButtonPhase phase = ButtonPhase::kReleased;
        bool sample_pressed = false;
        int64_t sample_since_us = -1;
        int64_t press_since_us = 0;
    };

    Gpba02b* extender_ = nullptr;
    ButtonState up_;
    ButtonState down_;

    /*
    brief : Run the button peripheral's polling task.
    argu in: context - the board-lifetime button peripheral.
    argu out: None; runs for the lifetime of the board.
    */
    static void _button_run_task(void* context);

    /*
    brief : Read both input levels in one SPI transaction and process each button.
    argu in: None.
    argu out: None; publishes completed gestures.
    */
    void button_poll_inputs();

    /*
    brief : Debounce a sample and classify one press as a click or a hold, never both.
    argu in: state - previous button state; pressed - active-low sample converted to a bool;
             now_us - monotonic sample time in microseconds.
    argu out: state - updated button state. Returns an action if one is ready to publish.
    */
    static std::optional<ButtonAction> _button_update_sample(ButtonState& state, bool pressed,
                                                             int64_t now_us);

    /*
    brief : Notify the signal bus of a button gesture.
    argu in: button - UP or DOWN; action - click or hold.
    argu out: None; a failed enqueue is logged.
    */
    static void _button_publish_action(ButtonId button, ButtonAction action);

public:
    /*
    brief : Configure PA0 and PA1 as ordinary pull-up inputs and start the poll task.
    argu in: extender - initialized GPBA02B driver that outlives the task.
    argu out: ESP_OK or an ESP-IDF error code. Call once during board startup.
    */
    esp_err_t button_start_task(Gpba02b& extender);
};

#endif
