#ifndef JOHNGAO_CAMERA_UI_H_
#define JOHNGAO_CAMERA_UI_H_

#include <lvgl.h>
#include <stdint.h>

enum class CameraAction : uint8_t {
    kCapture,
    kLive,
    kExit,
    kCount,
};

class CameraUi {
private:
    lv_obj_t* screen_ = nullptr;
    lv_obj_t* image_ = nullptr;
    lv_obj_t* status_ = nullptr;
    lv_obj_t* buttons_[static_cast<int>(CameraAction::kCount)] = {};
    lv_image_dsc_t descriptor_ = {};
    void (*on_action_)(void*, CameraAction) = nullptr;
    void* context_ = nullptr;

    /*
    brief : Identify the pressed control and send its action to the runtime.
    argu in: event - an LVGL click event associated with this view.
    argu out: None.
    */
    static void _camera_handle_touch(lv_event_t* event);

public:
    /*
    brief : Build and load the camera screen on the LVGL task.
    argu in: on_action - touch action callback; context - callback argument.
    argu out: True on success.
    */
    bool camera_create_view(void (*on_action)(void*, CameraAction), void* context);

    /*
    brief : Draw the selected physical-button control.
    argu in: selected - highlighted control.
    argu out: None.
    */
    void camera_focus_action(CameraAction selected);

    /*
    brief : Display a status or error message beneath the preview.
    argu in: text - status text copied by LVGL.
    argu out: None.
    */
    void camera_show_status(const char* text);

    /*
    brief : Borrow and display a completed 320x320 RGB565 frame.
    argu in: pixels - frame kept valid until replaced or the view is destroyed.
    argu out: None; the previous frame is no longer referenced.
    */
    void camera_show_frame(const uint16_t* pixels);

    /*
    brief : Return to the desktop and delete the camera view.
    argu in: home - previously loaded desktop screen.
    argu out: None; frame memory may now be released.
    */
    void camera_destroy_view(lv_obj_t* home);
};

#endif
