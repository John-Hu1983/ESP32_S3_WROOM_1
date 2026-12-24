#define JOHNGAO_CAMERA_UI_INTERNAL
#include "app/camera/camera_ui.h"

#include "config.h"

#include <src/misc/cache/instance/lv_image_cache.h>

static const char* const button_names[] = {"Capture", "Live", "Exit", "Bright", "Contrast", "Color", "Exposure", "Gain", "WB", "Sharp", "Mirror", "Flip", "Bars"};
static const char* const setting_names[] = {"Brightness", "Contrast", "Saturation", "Exposure target", "Gain", "White balance", "Sharpness", "Mirror", "Flip", "Test bars"};
_Static_assert(sizeof(button_names) / sizeof(*button_names) == CAMERA_ACTION_COUNT, "Missing camera control labels");
_Static_assert(sizeof(setting_names) / sizeof(*setting_names) == CAMERA_SETTING_COUNT, "Missing camera setting labels");

static void camera_handle_touch(lv_event_t* event) {
    CameraUi* ui = lv_event_get_user_data(event);
    const lv_obj_t* button = lv_event_get_target(event);
    for (int i = 0; i < CAMERA_ACTION_COUNT; ++i) {
        if (button == ui->buttons[i]) {
            ui->on_action(ui->context, (CameraAction)i);
            return;
        }
    }
}

bool camera_ui_create(CameraUi* ui, CameraActionCallback on_action, void* context) {
    ui->screen = lv_obj_create(NULL);
    if (!ui->screen) {
        return false;
    }
    ui->on_action = on_action;
    ui->context = context;
    lv_obj_set_size(ui->screen, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_obj_remove_flag(ui->screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui->screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_pad_all(ui->screen, 0, 0);
    lv_obj_set_style_border_width(ui->screen, 0, 0);

    lv_obj_t* panel = lv_obj_create(ui->screen);
    ui->image = lv_image_create(ui->screen);
    if (!panel || !ui->image) {
        goto fail;
    }
    lv_obj_set_pos(ui->image, 0, 0);
    lv_obj_set_size(ui->image, CAMERA_PREVIEW_SIZE, CAMERA_PREVIEW_SIZE);

    lv_obj_set_pos(panel, 0, CAMERA_PREVIEW_SIZE);
    lv_obj_set_size(panel, DISPLAY_WIDTH, DISPLAY_HEIGHT - CAMERA_PREVIEW_SIZE);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_radius(panel, 0, 0);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x162334), 0);
    lv_obj_set_style_text_color(panel, lv_color_white(), 0);
    lv_obj_set_style_text_font(panel, &lv_font_montserrat_14, 0);

    ui->status = lv_label_create(panel);
    if (!ui->status) {
        goto fail;
    }
    lv_obj_set_pos(ui->status, 8, 4);
    lv_obj_set_width(ui->status, DISPLAY_WIDTH - 16);
    lv_label_set_long_mode(ui->status, LV_LABEL_LONG_WRAP);
    lv_label_set_text(ui->status, "Starting camera...");

    enum { COLUMNS = 4, PITCH = DISPLAY_WIDTH / COLUMNS };
    for (int i = 0; i < CAMERA_ACTION_COUNT; ++i) {
        lv_obj_t* button = lv_button_create(panel);
        lv_obj_t* label = button ? lv_label_create(button) : NULL;
        if (!label) {
            goto fail;
        }
        ui->buttons[i] = button;
        lv_obj_set_pos(button, 4 + (i % COLUMNS) * PITCH, 44 + (i / COLUMNS) * 28);
        lv_obj_set_size(button, PITCH - 8, 24);
        lv_obj_add_event_cb(button, camera_handle_touch, LV_EVENT_CLICKED, ui);
        lv_label_set_text(label, button_names[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
        lv_obj_center(label);
    }

    lv_screen_load(ui->screen);
    return true;

fail:
    lv_obj_delete(ui->screen);
    *ui = (CameraUi){0};
    return false;
}

void camera_ui_focus_action(CameraUi* ui, CameraAction selected) {
    for (int i = 0; i < CAMERA_ACTION_COUNT; ++i) {
        const bool focused = i == (int)selected;
        lv_obj_set_style_bg_color(ui->buttons[i], lv_color_hex(focused ? 0x2679be : 0x30445a), 0);
        lv_obj_set_style_border_color(ui->buttons[i], lv_color_white(), 0);
        lv_obj_set_style_border_width(ui->buttons[i], focused ? 2 : 0, 0);
    }
}

void camera_ui_show_setting(CameraUi* ui, CameraSetting setting, const char* value) {
    lv_label_set_text_fmt(ui->status, "%s: %s", setting_names[setting], value);
}

void camera_ui_show_status(CameraUi* ui, const char* text) {
    lv_label_set_text(ui->status, text);
}

void camera_ui_show_frame(CameraUi* ui, const uint16_t* pixels) {
    lv_image_cache_drop(&ui->descriptor);
    ui->descriptor.header.magic = LV_IMAGE_HEADER_MAGIC;
    ui->descriptor.header.cf = LV_COLOR_FORMAT_RGB565;
    ui->descriptor.header.w = CAMERA_PREVIEW_SIZE;
    ui->descriptor.header.h = CAMERA_PREVIEW_SIZE;
    ui->descriptor.header.stride = CAMERA_PREVIEW_SIZE * sizeof(uint16_t);
    ui->descriptor.data_size = CAMERA_PREVIEW_SIZE * CAMERA_PREVIEW_SIZE * sizeof(uint16_t);
    ui->descriptor.data = (const uint8_t*)pixels;
    lv_image_set_src(ui->image, &ui->descriptor);
    lv_obj_invalidate(ui->image);
}

void camera_ui_destroy(CameraUi* ui, lv_obj_t* home) {
    lv_screen_load(home);
    lv_obj_delete(ui->screen);
    lv_image_cache_drop(&ui->descriptor);
    *ui = (CameraUi){0};
}
