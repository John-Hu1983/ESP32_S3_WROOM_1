#ifndef JOHNGAO_CAMERA_RUNTIME_H_
#define JOHNGAO_CAMERA_RUNTIME_H_

#include "app/camera/camera_ui.h"
#include "device/keyboard/keyboard.h"

#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <stdatomic.h>

enum { CAMERA_SLOT_COUNT = 2 };

typedef struct CameraApp CameraApp;
struct CameraApp {
    CameraUi ui;
    lv_obj_t* home;
    CameraAction selected;
    CameraSetting editing;
    int shown_setting;
    QueueHandle_t setting_queue;
    atomic_int settings[CAMERA_SETTING_COUNT];
    bool closing;
    bool frozen;
    bool error_shown;
    int displayed_slot;

    /* The worker writes free slots; LVGL releases the previous slot after replacing its image. */
    uint16_t* frames[CAMERA_SLOT_COUNT];
    atomic_uint free_slots;
    atomic_int ready_slot;
    atomic_bool stop_requested;
    atomic_bool worker_done;
    atomic_int worker_error;
};

#ifdef __cplusplus
extern "C" {
#endif

/* Open the camera from the LVGL task, starting from a zero-initialized app. */
void camera_open_app(CameraApp* app, lv_obj_t* home);

/* Report whether the camera owns input focus, including while closing. */
bool camera_is_open(const CameraApp* app);

/* On the LVGL task, navigate or adjust a setting on click, and activate or leave it on hold. */
void camera_handle_button(CameraApp* app, const ButtonEvent* event);

/* On the LVGL task, display a ready frame or finish closing after the worker releases the driver. */
void camera_update_view(CameraApp* app);

#ifdef __cplusplus
}
#endif

#ifdef JOHNGAO_CAMERA_RUNTIME_INTERNAL
typedef struct {
    CameraSetting setting;
    int step;
} CameraSettingRequest;

/* Dispatch a control selected by touch on the LVGL task. */
static void camera_handle_action(void* context, CameraAction action);

/* Run acquisition, then notify LVGL after the physical driver is released. */
static void camera_run_worker(void* context);

/* Apply pending settings and publish complete frames only in slots not used by LVGL. */
static esp_err_t camera_produce_frames(CameraApp* app);

/* Freeze or resume preview, start editing a setting, or request shutdown. */
static void camera_apply_action(CameraApp* app, CameraAction action);

/* Queue a setting read or one adjustment step without blocking LVGL. */
static void camera_queue_setting(CameraApp* app, int step);

/* Refresh the selected setting's label from the worker's confirmed result. */
static void camera_show_setting(CameraApp* app, bool force);
#endif

#endif
