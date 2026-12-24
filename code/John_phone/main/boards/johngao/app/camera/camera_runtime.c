#define JOHNGAO_CAMERA_RUNTIME_INTERNAL
#include "app/camera/camera_runtime.h"

#include "app/camera/camera_phy.h"

#include <esp_check.h>
#include <esp_heap_caps.h>
#include <freertos/task.h>
#include <stdio.h>

#define TAG "CameraApp"

enum {
    CAMERA_FRAME_BYTES = CAMERA_PREVIEW_SIZE * CAMERA_PREVIEW_SIZE * sizeof(uint16_t),
    CAMERA_ALL_SLOTS_FREE = (1U << CAMERA_SLOT_COUNT) - 1,
    CAMERA_SETTING_PENDING = -128,
    CAMERA_SETTING_FAILED = -127,
};

static void camera_handle_action(void* context, CameraAction action) {
    camera_apply_action(context, action);
}

static void camera_run_worker(void* context) {
    CameraApp* app = context;
    atomic_store(&app->worker_error, camera_produce_frames(app));
    atomic_store(&app->worker_done, true);
    vTaskDelete(NULL);
}

static esp_err_t camera_produce_frames(CameraApp* app) {
    if (atomic_load(&app->stop_requested)) {
        return ESP_OK;
    }

    CameraPhy camera = {0};
    esp_err_t ret = ESP_OK;
    ESP_GOTO_ON_ERROR(camera_open_sensor(&camera), done, TAG, "Cannot start preview");
    for (int i = 0; i < CAMERA_SLOT_COUNT; ++i) {
        app->frames[i] = heap_caps_malloc(CAMERA_FRAME_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        ESP_GOTO_ON_FALSE(app->frames[i], ESP_ERR_NO_MEM, done, TAG, "Cannot allocate a preview buffer in PSRAM");
    }

    while (!atomic_load(&app->stop_requested)) {
        CameraSettingRequest request;
        if (xQueueReceive(app->setting_queue, &request, 0) == pdTRUE) {
            int value = CAMERA_SETTING_FAILED;
            const esp_err_t err = camera_adjust_setting(&camera, request.setting, request.step, &value);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Cannot adjust camera setting %u: %s", (unsigned)request.setting, esp_err_to_name(err));
            }
            atomic_store(&app->settings[request.setting], value);
        }

        const unsigned free_slots = atomic_load(&app->free_slots);
        if (free_slots != 0 && atomic_load(&app->ready_slot) < 0) {
            const int slot = (free_slots & 1U) ? 0 : 1;
            atomic_fetch_and(&app->free_slots, ~(1U << slot));
            const esp_err_t err = camera_read_preview(&camera, app->frames[slot]);
            if (atomic_load(&app->stop_requested)) {
                break;
            }
            ESP_GOTO_ON_ERROR(err, done, TAG, "Preview stopped");
            atomic_store(&app->ready_slot, slot);
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }

done:
    camera_close_sensor(&camera);
    return ret;
}

void camera_open_app(CameraApp* app, lv_obj_t* home) {
    if (!app || !home || camera_is_open(app)) {
        return;
    }
    if (!camera_ui_create(&app->ui, camera_handle_action, app)) {
        ESP_LOGE(TAG, "Cannot create camera screen");
        return;
    }

    app->home = home;
    app->selected = CAMERA_ACTION_CAPTURE;
    app->editing = CAMERA_SETTING_COUNT;
    app->shown_setting = CAMERA_SETTING_PENDING;
    app->displayed_slot = -1;
    app->closing = false;
    app->frozen = false;
    app->error_shown = false;
    for (int i = 0; i < CAMERA_SETTING_COUNT; ++i) {
        atomic_init(&app->settings[i], CAMERA_SETTING_PENDING);
    }
    atomic_init(&app->stop_requested, false);
    atomic_init(&app->worker_error, ESP_OK);
    atomic_init(&app->worker_done, false);
    atomic_init(&app->ready_slot, -1);
    atomic_init(&app->free_slots, CAMERA_ALL_SLOTS_FREE);
    camera_ui_focus_action(&app->ui, app->selected);

    app->setting_queue = xQueueCreate(8, sizeof(CameraSettingRequest));
    if (!app->setting_queue) {
        ESP_LOGE(TAG, "Cannot allocate the camera settings queue");
        atomic_store(&app->worker_error, ESP_ERR_NO_MEM);
        atomic_store(&app->worker_done, true);
        return;
    }
    if (xTaskCreate(camera_run_worker, "camera_app", 6144, app, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
        ESP_LOGE(TAG, "Cannot start the camera worker");
        atomic_store(&app->worker_error, ESP_ERR_NO_MEM);
        atomic_store(&app->worker_done, true);
    }
}

bool camera_is_open(const CameraApp* app) {
    return app && app->home;
}

void camera_handle_button(CameraApp* app, const ButtonEvent* event) {
    if (!camera_is_open(app) || app->closing || !event) {
        return;
    }
    switch (event->action) {
        case kBtnClick: {
            if (app->editing != CAMERA_SETTING_COUNT) {
                camera_queue_setting(app, event->button == kBtnUp ? 1 : -1);
                break;
            }
            const int step = event->button == kBtnUp ? -1 : 1;
            app->selected = ((int)app->selected + step + CAMERA_ACTION_COUNT) % CAMERA_ACTION_COUNT;
            camera_ui_focus_action(&app->ui, app->selected);
            break;
        }
        case kBtnHold:
            if (app->editing != CAMERA_SETTING_COUNT) {
                app->editing = CAMERA_SETTING_COUNT;
                camera_ui_show_status(&app->ui, app->displayed_slot >= 0 ? "Live preview" : "Waiting for the first frame...");
            } else {
                camera_apply_action(app, app->selected);
            }
            break;
    }
}

static void camera_queue_setting(CameraApp* app, int step) {
    const CameraSettingRequest request = {app->editing, step};
    if (xQueueSend(app->setting_queue, &request, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Camera settings queue is full");
        camera_ui_show_status(&app->ui, "Camera busy; try again");
        app->shown_setting = CAMERA_SETTING_FAILED;
    }
}

static void camera_show_setting(CameraApp* app, bool force) {
    const CameraSetting setting = app->editing;
    const int result = atomic_load(&app->settings[setting]);
    if (!force && result == app->shown_setting) {
        return;
    }
    app->shown_setting = result;

    if (result == CAMERA_SETTING_PENDING) {
        camera_ui_show_setting(&app->ui, setting, "Reading...");
    } else if (result == CAMERA_SETTING_FAILED) {
        camera_ui_show_setting(&app->ui, setting, "Unavailable");
    } else if (setting >= CAMERA_SETTING_SHARPNESS) {
        camera_ui_show_setting(&app->ui, setting, result != 0 ? "On" : "Off");
    } else if (result == 0 && (setting == CAMERA_SETTING_GAIN || setting == CAMERA_SETTING_WHITE_BALANCE)) {
        camera_ui_show_setting(&app->ui, setting, "Auto");
    } else {
        char value[16];
        snprintf(value, sizeof(value), "%d", result);
        camera_ui_show_setting(&app->ui, setting, value);
    }
}

static void camera_apply_action(CameraApp* app, CameraAction action) {
    if (app->closing || (atomic_load(&app->worker_done) && action != CAMERA_ACTION_EXIT)) {
        return;
    }
    app->selected = action;
    camera_ui_focus_action(&app->ui, app->selected);
    app->editing = CAMERA_SETTING_COUNT;

    if (action >= CAMERA_ACTION_FIRST_SETTING && action < CAMERA_ACTION_COUNT) {
        app->editing = (CameraSetting)(action - CAMERA_ACTION_FIRST_SETTING);
        app->frozen = false;
        camera_show_setting(app, true);
        camera_queue_setting(app, 0);
        return;
    }
    switch (action) {
        case CAMERA_ACTION_CAPTURE:
            if (app->displayed_slot >= 0) {
                app->frozen = true;
                camera_ui_show_status(&app->ui, "Photo held in RAM (not saved)");
            } else {
                camera_ui_show_status(&app->ui, "Waiting for the first frame...");
            }
            break;
        case CAMERA_ACTION_LIVE:
            app->frozen = false;
            camera_ui_show_status(&app->ui, app->displayed_slot >= 0 ? "Live preview" : "Waiting for the first frame...");
            break;
        case CAMERA_ACTION_EXIT:
            app->closing = true;
            atomic_store(&app->stop_requested, true);
            camera_ui_show_status(&app->ui, "Closing camera...");
            break;
        default:
            break;
    }
}

void camera_update_view(CameraApp* app) {
    if (!camera_is_open(app)) {
        return;
    }
    if (atomic_load(&app->worker_done)) {
        if (app->closing) {
            camera_ui_destroy(&app->ui, app->home);
            if (app->setting_queue) {
                vQueueDelete(app->setting_queue);
                app->setting_queue = NULL;
            }
            for (int i = 0; i < CAMERA_SLOT_COUNT; ++i) {
                heap_caps_free(app->frames[i]);
                app->frames[i] = NULL;
            }
            app->home = NULL;
        } else if (!app->error_shown) {
            app->editing = CAMERA_SETTING_COUNT;
            const esp_err_t err = atomic_load(&app->worker_error);
            if (err == ESP_ERR_NOT_SUPPORTED) {
                camera_ui_show_status(&app->ui, "Camera unavailable. Verify I/O and check BF20A6 settings.");
            } else {
                char text[64];
                snprintf(text, sizeof(text), "Camera error: %s", esp_err_to_name(err));
                camera_ui_show_status(&app->ui, text);
            }
            app->selected = CAMERA_ACTION_EXIT;
            camera_ui_focus_action(&app->ui, app->selected);
            app->error_shown = true;
        }
        return;
    }
    if (app->editing != CAMERA_SETTING_COUNT) {
        camera_show_setting(app, false);
    }
    if (app->closing || app->frozen) {
        return;
    }

    const int slot = atomic_exchange(&app->ready_slot, -1);
    if (slot >= 0) {
        camera_ui_show_frame(&app->ui, app->frames[slot]);
        if (app->displayed_slot >= 0) {
            atomic_fetch_or(&app->free_slots, 1U << app->displayed_slot);
        } else if (app->editing == CAMERA_SETTING_COUNT) {
            camera_ui_show_status(&app->ui, "Live preview");
        }
        app->displayed_slot = slot;
    }
}
