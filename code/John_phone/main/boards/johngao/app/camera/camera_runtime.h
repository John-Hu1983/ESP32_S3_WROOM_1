#ifndef JOHNGAO_CAMERA_RUNTIME_H_
#define JOHNGAO_CAMERA_RUNTIME_H_

#include "app/camera/camera_ui.h"
#include "device/keyboard/keyboard.h"

#include <esp_err.h>
#include <atomic>

class CameraApp {
private:
    static constexpr int kSlotCount = 2;
    static constexpr unsigned kAllSlotsFree = (1U << kSlotCount) - 1;

    CameraUi ui_;
    lv_obj_t* home_ = nullptr;
    CameraAction selected_ = CameraAction::kCapture;
    bool closing_ = false;
    bool frozen_ = false;
    bool error_shown_ = false;
    int displayed_slot_ = -1;

    // The worker writes free slots. LVGL returns the previous slot only after replacing its image.
    uint16_t* frames_[kSlotCount] = {};
    std::atomic<unsigned> free_slots_{kAllSlotsFree};
    std::atomic<int> ready_slot_{-1};
    std::atomic<bool> stop_requested_{false};
    std::atomic<bool> worker_done_{true};
    std::atomic<esp_err_t> worker_error_{ESP_OK};

    /*
    brief : Handle a control selected by touch on the LVGL task.
    argu in: context - this application; action - selected control.
    argu out: None.
    */
    static void _camera_handle_action(void* context, CameraAction action);

    /*
    brief : Run camera acquisition, then release the physical driver before notifying LVGL.
    argu in: context - this application, which outlives the worker.
    argu out: None.
    */
    static void _camera_run_worker(void* context);

    /*
    brief : Produce complete preview frames without writing into the slot displayed by LVGL.
    argu in: None; called on the camera worker.
    argu out: ESP_OK on stop, or an initialization/capture error.
    */
    esp_err_t camera_produce_frames();

    /*
    brief : Freeze the displayed frame, resume live preview, or request shutdown.
    argu in: action - selected control.
    argu out: None.
    */
    void camera_apply_action(CameraAction action);

public:
    /*
    brief : Show the camera page and start a capture worker.
    argu in: home - screen to restore on exit; call on the LVGL task.
    argu out: None; failures are displayed on the camera screen.
    */
    void camera_open_app(lv_obj_t* home);

    /*
    brief : Check whether the camera page is active, including while closing.
    argu in: None; call on the LVGL task.
    argu out: True while the app owns input focus.
    */
    bool camera_is_open() const { return home_ != nullptr; }

    /*
    brief : Move the selected control on click or run it on hold.
    argu in: event - keyboard event delivered on the LVGL task.
    argu out: None.
    */
    void camera_handle_button(const ButtonEvent& event);

    /*
    brief : Display a ready frame or finish closing after the worker releases the driver.
    argu in: None; call on the LVGL task only.
    argu out: None.
    */
    void camera_update_view();
};

#endif
