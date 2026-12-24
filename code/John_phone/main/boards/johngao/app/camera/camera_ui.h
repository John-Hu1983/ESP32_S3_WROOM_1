#ifndef JOHNGAO_CAMERA_UI_H_
#define JOHNGAO_CAMERA_UI_H_

#include "app/camera/camera_types.h"

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CAMERA_ACTION_CAPTURE,
    CAMERA_ACTION_LIVE,
    CAMERA_ACTION_EXIT,
    CAMERA_ACTION_FIRST_SETTING,
    CAMERA_ACTION_COUNT = CAMERA_ACTION_FIRST_SETTING + CAMERA_SETTING_COUNT,
} CameraAction;

typedef void (*CameraActionCallback)(void* context, CameraAction action);

typedef struct {
    lv_obj_t* screen;
    lv_obj_t* image;
    lv_obj_t* status;
    lv_obj_t* buttons[CAMERA_ACTION_COUNT];
    lv_image_dsc_t descriptor;
    CameraActionCallback on_action;
    void* context;
} CameraUi;

/* Build and load a camera screen on the LVGL task, or return false without loading it. */
bool camera_ui_create(CameraUi* ui, CameraActionCallback on_action, void* context);

/* Highlight the control selected by the physical buttons. */
void camera_ui_focus_action(CameraUi* ui, CameraAction selected);

/* Display the selected setting and its last confirmed value, if available. */
void camera_ui_show_setting(CameraUi* ui, CameraSetting setting, const char* value);

/* Display status text copied by LVGL. */
void camera_ui_show_status(CameraUi* ui, const char* text);

/* Borrow a completed RGB565 frame until it is replaced or the view is destroyed. */
void camera_ui_show_frame(CameraUi* ui, const uint16_t* pixels);

/* Restore the desktop and delete the view before its frames are released. */
void camera_ui_destroy(CameraUi* ui, lv_obj_t* home);

#ifdef JOHNGAO_CAMERA_UI_INTERNAL
/* Identify a clicked LVGL control and send its action to the runtime. */
static void camera_handle_touch(lv_event_t* event);
#endif

#endif
