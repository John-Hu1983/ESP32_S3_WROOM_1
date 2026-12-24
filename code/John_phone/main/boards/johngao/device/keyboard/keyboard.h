#ifndef JOHNGAO_KEYBOARD_H_
#define JOHNGAO_KEYBOARD_H_

#include <esp_err.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    kBtnUp,
    kBtnDown,
} BtnId;

typedef enum {
    kBtnClick,
    kBtnHold,
} BtnAction;

typedef struct {
    BtnId button;
    BtnAction action;
} ButtonEvent;

typedef struct Gpba02b Gpba02b;

typedef enum {
    kButtonReleased,
    kButtonPressed,
    kButtonHeld,
    kButtonWaitForRelease,
} ButtonPhase;

typedef struct {
    ButtonPhase phase;
    bool sample_pressed;
    int64_t sample_since_us;
    int64_t press_since_us;
} ButtonState;

typedef struct {
    Gpba02b* extender;
    ButtonState up;
    ButtonState down;
} Gpba02bButtons;

/*
brief : Configure PA0/PA1 as pull-up inputs and start the polling task.
argu in: self - zero-initialized button peripheral; extender - initialized GPBA02B.
         Both objects must outlive the polling task.
argu out: ESP_OK or an ESP-IDF error code. Call once during board startup.
*/
esp_err_t button_start_task(Gpba02bButtons* self, Gpba02b* extender);

/*
 * Internal helpers in the implementation:
 * _button_update_sample debounces an active-low sample and reports at most one
 * click or hold per press, writing the output action only if it returns true.
 * _button_publish_action sends a copy to the signal bus without blocking.
 * _button_run_task reads both inputs together; after a failed read it suppresses
 * gestures until a stable release, so a broken press cannot become a click.
 */

#endif
