#include "app/camera/camera_runtime.h"

#include "app/camera/camera_phy.h"

#include <esp_check.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>

#define TAG "CameraApp"

constexpr size_t kCameraFrameBytes = kCameraPreviewSize * kCameraPreviewSize * sizeof(uint16_t);
constexpr int kCameraActionCount = static_cast<int>(CameraAction::kCount);

void CameraApp::_camera_handle_action(void* context, CameraAction action) { static_cast<CameraApp*>(context)->camera_apply_action(action); }

void CameraApp::_camera_run_worker(void* context) {
    auto* app = static_cast<CameraApp*>(context);
    app->worker_error_.store(app->camera_produce_frames());
    app->worker_done_.store(true);
    vTaskDelete(nullptr);
}

esp_err_t CameraApp::camera_produce_frames() {
    if (stop_requested_.load()) {
        return ESP_OK;
    }

    CameraPhy camera;
    ESP_RETURN_ON_ERROR(camera.camera_open_sensor(), TAG, "Cannot start preview");
    for (auto& pixels : frames_) {
        pixels = static_cast<uint16_t*>(heap_caps_malloc(kCameraFrameBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        ESP_RETURN_ON_FALSE(pixels, ESP_ERR_NO_MEM, TAG, "Cannot allocate a preview buffer in PSRAM");
    }

    while (!stop_requested_.load()) {
        const unsigned free = free_slots_.load();
        if (free != 0 && ready_slot_.load() < 0) {
            const int slot = (free & 1U) ? 0 : 1;
            free_slots_.fetch_and(~(1U << slot));
            const auto err = camera.camera_read_preview(frames_[slot]);
            if (stop_requested_.load()) {
                return ESP_OK;
            }
            ESP_RETURN_ON_ERROR(err, TAG, "Preview stopped");
            ready_slot_.store(slot);
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
    return ESP_OK;
}

void CameraApp::camera_open_app(lv_obj_t* home) {
    if (camera_is_open()) {
        return;
    }
    if (!ui_.camera_create_view(_camera_handle_action, this)) {
        ESP_LOGE(TAG, "Cannot create camera screen");
        return;
    }

    home_ = home;
    selected_ = CameraAction::kCapture;
    displayed_slot_ = -1;
    closing_ = false;
    frozen_ = false;
    error_shown_ = false;
    stop_requested_.store(false);
    worker_error_.store(ESP_OK);
    worker_done_.store(false);
    ready_slot_.store(-1);
    free_slots_.store(kAllSlotsFree);
    ui_.camera_focus_action(selected_);

    if (xTaskCreate(_camera_run_worker, "camera_app", 6144, this, tskIDLE_PRIORITY + 1, nullptr) != pdPASS) {
        ESP_LOGE(TAG, "Cannot start the camera worker");
        worker_error_.store(ESP_ERR_NO_MEM);
        worker_done_.store(true);
    }
}

void CameraApp::camera_handle_button(const ButtonEvent& event) {
    if (closing_) {
        return;
    }
    switch (event.action) {
        case BtnAction::kClick: {
            const int step = event.button == BtnId::kUp ? -1 : 1;
            selected_ = static_cast<CameraAction>((static_cast<int>(selected_) + step + kCameraActionCount) % kCameraActionCount);
            ui_.camera_focus_action(selected_);
            break;
        }
        case BtnAction::kHold:
            camera_apply_action(selected_);
            break;
    }
}

void CameraApp::camera_apply_action(CameraAction action) {
    if (closing_) {
        return;
    }
    selected_ = action;
    ui_.camera_focus_action(selected_);

    if (worker_done_.load() && action != CameraAction::kExit) {
        return;
    }
    switch (action) {
        case CameraAction::kCapture:
            if (displayed_slot_ >= 0) {
                frozen_ = true;
                ui_.camera_show_status("Photo held in RAM (not saved)");
            } else {
                ui_.camera_show_status("Waiting for the first frame...");
            }
            break;
        case CameraAction::kLive:
            frozen_ = false;
            ui_.camera_show_status(displayed_slot_ >= 0 ? "Live preview" : "Waiting for the first frame...");
            break;
        case CameraAction::kExit:
            closing_ = true;
            stop_requested_.store(true);
            ui_.camera_show_status("Closing camera...");
            break;
        case CameraAction::kCount:
            break;
    }
}

void CameraApp::camera_update_view() {
    if (worker_done_.load()) {
        if (closing_) {
            ui_.camera_destroy_view(home_);
            for (auto& pixels : frames_) {
                heap_caps_free(pixels);
                pixels = nullptr;
            }
            home_ = nullptr;
        } else if (!error_shown_) {
            const auto err = worker_error_.load();
            if (err == ESP_ERR_NOT_SUPPORTED) {
                ui_.camera_show_status("Camera unavailable. Verify I/O and check BF20A6 settings.");
            } else {
                char text[64];
                snprintf(text, sizeof(text), "Camera error: %s", esp_err_to_name(err));
                ui_.camera_show_status(text);
            }
            selected_ = CameraAction::kExit;
            ui_.camera_focus_action(selected_);
            error_shown_ = true;
        }
        return;
    }
    if (closing_ || frozen_) {
        return;
    }

    const int slot = ready_slot_.exchange(-1);
    if (slot >= 0) {
        ui_.camera_show_frame(frames_[slot]);
        if (displayed_slot_ >= 0) {
            free_slots_.fetch_or(1U << displayed_slot_);
        } else {
            ui_.camera_show_status("Live preview");
        }
        displayed_slot_ = slot;
    }
}
