#include "app/camera/camera_ui.h"

#include "app/camera/camera_phy.h"
#include "config.h"

#include <src/misc/cache/instance/lv_image_cache.h>

constexpr const char* kCameraButtonNames[] = {"Capture", "Live", "Exit"};

void CameraUi::_camera_handle_touch(lv_event_t* event) {
    auto* self = static_cast<CameraUi*>(lv_event_get_user_data(event));
    const auto* button = lv_event_get_target(event);
    for (int i = 0; i < static_cast<int>(CameraAction::kCount); ++i) {
        if (button == self->buttons_[i]) {
            self->on_action_(self->context_, static_cast<CameraAction>(i));
            return;
        }
    }
}

bool CameraUi::camera_create_view(void (*on_action)(void*, CameraAction), void* context) {
    screen_ = lv_obj_create(nullptr);
    if (!screen_) {
        return false;
    }
    on_action_ = on_action;
    context_ = context;
    lv_obj_set_size(screen_, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_obj_remove_flag(screen_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen_, lv_color_hex(0x000000), 0);
    lv_obj_set_style_pad_all(screen_, 0, 0);
    lv_obj_set_style_border_width(screen_, 0, 0);

    auto* panel = lv_obj_create(screen_);
    image_ = lv_image_create(screen_);
    if (!panel || !image_) {
        lv_obj_delete(screen_);
        screen_ = nullptr;
        return false;
    }
    lv_obj_set_pos(image_, 0, 0);
    lv_obj_set_size(image_, kCameraPreviewSize, kCameraPreviewSize);

    lv_obj_set_pos(panel, 0, kCameraPreviewSize);
    lv_obj_set_size(panel, DISPLAY_WIDTH, DISPLAY_HEIGHT - kCameraPreviewSize);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_radius(panel, 0, 0);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x162334), 0);
    lv_obj_set_style_text_color(panel, lv_color_white(), 0);
    lv_obj_set_style_text_font(panel, &lv_font_montserrat_14, 0);

    status_ = lv_label_create(panel);
    if (!status_) {
        lv_obj_delete(screen_);
        screen_ = nullptr;
        return false;
    }
    lv_obj_set_pos(status_, 12, 12);
    lv_obj_set_width(status_, DISPLAY_WIDTH - 24);
    lv_label_set_long_mode(status_, LV_LABEL_LONG_WRAP);
    lv_label_set_text(status_, "Starting camera...");

    for (int i = 0; i < static_cast<int>(CameraAction::kCount); ++i) {
        auto* button = lv_button_create(panel);
        auto* label = button ? lv_label_create(button) : nullptr;
        if (!label) {
            lv_obj_delete(screen_);
            screen_ = nullptr;
            return false;
        }
        buttons_[i] = button;
        lv_obj_set_pos(button, 10 + i * 103, 70);
        lv_obj_set_size(button, 94, 46);
        lv_obj_add_event_cb(button, _camera_handle_touch, LV_EVENT_CLICKED, this);
        lv_label_set_text(label, kCameraButtonNames[i]);
        lv_obj_center(label);
    }

    auto* hint = lv_label_create(panel);
    if (!hint) {
        lv_obj_delete(screen_);
        screen_ = nullptr;
        return false;
    }
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(hint, 12, 132);
    lv_label_set_text(hint, "Short press: select   Hold: confirm");

    lv_screen_load(screen_);
    return true;
}

void CameraUi::camera_focus_action(CameraAction selected) {
    for (int i = 0; i < static_cast<int>(CameraAction::kCount); ++i) {
        const bool focused = i == static_cast<int>(selected);
        lv_obj_set_style_bg_color(buttons_[i], lv_color_hex(focused ? 0x2679BE : 0x30445A), 0);
        lv_obj_set_style_border_color(buttons_[i], lv_color_white(), 0);
        lv_obj_set_style_border_width(buttons_[i], focused ? 2 : 0, 0);
    }
}

void CameraUi::camera_show_status(const char* text) { lv_label_set_text(status_, text); }

void CameraUi::camera_show_frame(const uint16_t* pixels) {
    lv_image_cache_drop(&descriptor_);
    descriptor_.header.magic = LV_IMAGE_HEADER_MAGIC;
    descriptor_.header.cf = LV_COLOR_FORMAT_RGB565;
    descriptor_.header.w = kCameraPreviewSize;
    descriptor_.header.h = kCameraPreviewSize;
    descriptor_.header.stride = kCameraPreviewSize * sizeof(uint16_t);
    descriptor_.data_size = kCameraPreviewSize * kCameraPreviewSize * sizeof(uint16_t);
    descriptor_.data = reinterpret_cast<const uint8_t*>(pixels);
    lv_image_set_src(image_, &descriptor_);
    lv_obj_invalidate(image_);
}

void CameraUi::camera_destroy_view(lv_obj_t* home) {
    lv_screen_load(home);
    lv_obj_delete(screen_);
    lv_image_cache_drop(&descriptor_);
    descriptor_ = {};
    screen_ = nullptr;
}
