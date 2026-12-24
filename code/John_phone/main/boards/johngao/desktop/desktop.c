#define JOHNGAO_DESKTOP_INTERNAL
#include "desktop/desktop.h"

#include "bus/signal/signal_bus.h"
#include "config.h"
#include "device/keyboard/keyboard.h"

#include <esp_check.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <material_symbols.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define TAG "Desktop"

static const UBaseType_t kDesktopButtonQueueSize = 8;

static void _desktop_build_background(Desktop* self);
static void _desktop_build_status_bar(Desktop* self);
static void _desktop_build_header(Desktop* self);
static void _desktop_build_camera_card(Desktop* self);
static void _desktop_build_weather_card(Desktop* self);
static void _desktop_build_printer_card(Desktop* self);
static void _desktop_build_app_grid(Desktop* self);
static void _desktop_build_bottom_pill(Desktop* self);
static void _desktop_tick_ui(Desktop* self);
static void _desktop_on_button_event(void* context, esp_event_base_t base, int32_t event_id, void* data);
static void _desktop_open_camera(lv_event_t* event);

LV_FONT_DECLARE(lv_font_montserrat_12);
LV_FONT_DECLARE(lv_font_montserrat_14);
LV_FONT_DECLARE(lv_font_montserrat_16);
LV_FONT_DECLARE(lv_font_montserrat_20);
LV_FONT_DECLARE(lv_font_montserrat_38);
LV_FONT_DECLARE(font_material_symbols_16_4);
LV_FONT_DECLARE(font_material_symbols_20_4);
LV_FONT_DECLARE(font_material_symbols_30_4);

static const DesktopAppItem kDesktopApps[DESKTOP_APP_COUNT] = {
    {
        kDesktopAppCamera,
        "Camera",
        MATERIAL_SYMBOLS_PHOTO_CAMERA,
        0xEAEEF4,
        0xB9C3D4,
        0x1B365D,
        "card_camera.png",
        "Camera",
        "Open",
        0x2ECC71,
        "Hold or tap arrow",
    },
    {
        kDesktopAppAiAssistant,
        "AI Assistant",
        MATERIAL_SYMBOLS_ROBOT_2,
        0x8B89FA,
        0x5B4DF7,
        0xFFFFFF,
        "card_ai_assistant.png",
        "AI Assistant",
        "Online",
        0x00E5FF,
        "Ask XiaoZhi anything",
    },
    {
        kDesktopAppPrint,
        "Print",
        MATERIAL_SYMBOLS_EDIT_SQUARE,
        0xFB6F8C,
        0xE54B60,
        0xFFFFFF,
        "card_print.png",
        "Instant Print",
        "Ready",
        0x2ECC71,
        "Print photo or note",
    },
    {
        kDesktopAppGallery,
        "Gallery",
        MATERIAL_SYMBOLS_IMAGE,
        0x41B0F9,
        0x1581F8,
        0xFFFFFF,
        "card_gallery.png",
        "Gallery",
        "128 Pics",
        0x41B0F9,
        "Browse saved photos",
    },
    {
        kDesktopAppInspect,
        "Inspect",
        MATERIAL_SYMBOLS_SEARCH,
        0x7DEF94,
        0x2EB763,
        0xFFFFFF,
        "card_inspect.png",
        "Inspect",
        "Macro",
        0x7DEF94,
        "AI macro & OCR scan",
    },
    {
        kDesktopAppFilters,
        "Filters",
        MATERIAL_SYMBOLS_BRIGHTNESS_6,
        0xFFE055,
        0xFCA91B,
        0xFFFFFF,
        "card_filters.png",
        "Filters",
        "8 LUTs",
        0xFFE055,
        "Apply creative styles",
    },
    {
        kDesktopAppConnect,
        "Connect",
        MATERIAL_SYMBOLS_WIFI,
        0x4DBAFF,
        0x0E85F8,
        0xFFFFFF,
        "card_connect.png",
        "Connect",
        "Wi-Fi 2.4G",
        0x4DBAFF,
        "Wi-Fi, BLE & Cloud",
    },
    {
        kDesktopAppSettings,
        "Settings",
        MATERIAL_SYMBOLS_SETTINGS,
        0x8D98A9,
        0x5B677F,
        0xFFFFFF,
        "card_settings.png",
        "Settings",
        "System",
        0x8D98A9,
        "Display, audio & sys",
    },
};

Desktop* desktop_get_instance(void) {
    static Desktop instance = {.selected_app_index = -1};
    return &instance;
}

static void _desktop_on_timer(lv_timer_t* timer) {
    Desktop* self = lv_timer_get_user_data(timer);
    if (self != NULL) {
        _desktop_tick_ui(self);
    }
}

static void _desktop_on_app_click(lv_event_t* event) {
    Desktop* self = lv_event_get_user_data(event);
    lv_obj_t* button = lv_event_get_current_target_obj(event);
    for (uint8_t i = 0; i < DESKTOP_APP_COUNT; ++i) {
        if (self->app_btn[i] == button) {
            desktop_select_app(self, i);
            return;
        }
    }
}

esp_err_t desktop_init_ui(Desktop* self) {
    ESP_RETURN_ON_FALSE(self != NULL, ESP_ERR_INVALID_ARG, TAG, "Invalid desktop");
    if (self->initialized) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing Desktop Control Center (320x480)");

    self->button_events = xQueueCreate(kDesktopButtonQueueSize, sizeof(ButtonEvent));
    ESP_RETURN_ON_FALSE(self->button_events != NULL, ESP_ERR_NO_MEM, TAG, "Could not create desktop button queue");
    esp_err_t err = signal_subscribe_event(kSignalEventButton, _desktop_on_button_event, self);
    if (err != ESP_OK) {
        vQueueDelete(self->button_events);
        self->button_events = NULL;
        return err;
    }

    lvgl_port_lock(0);

    self->screen = lv_obj_create(NULL);
    lv_obj_set_size(self->screen, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_obj_set_scrollbar_mode(self->screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(self->screen, LV_OBJ_FLAG_SCROLLABLE);

    _desktop_build_background(self);
    _desktop_build_status_bar(self);
    _desktop_build_header(self);
    _desktop_build_camera_card(self);
    _desktop_build_weather_card(self);
    _desktop_build_printer_card(self);
    _desktop_build_app_grid(self);
    _desktop_build_bottom_pill(self);

    desktop_select_app(self, kDesktopAppCamera);

    lv_screen_load(self->screen);

    self->ui_timer = lv_timer_create(_desktop_on_timer, DESKTOP_TIMER_PERIOD_MS, self);

    lvgl_port_unlock();

    self->initialized = true;
    return ESP_OK;
}

static void _desktop_build_background(Desktop* self) {
    lv_obj_set_style_bg_color(self->screen, lv_color_hex(0x0A162B), 0);
    lv_obj_set_style_bg_grad_color(self->screen, lv_color_hex(0x050911), 0);
    lv_obj_set_style_bg_grad_dir(self->screen, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(self->screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->screen, 0, 0);
    lv_obj_set_style_pad_all(self->screen, 0, 0);

    lv_obj_t* glow_arc = lv_obj_create(self->screen);
    lv_obj_set_size(glow_arc, 240, 110);
    lv_obj_set_pos(glow_arc, -20, 10);
    lv_obj_set_style_radius(glow_arc, 55, 0);
    lv_obj_set_style_bg_color(glow_arc, lv_color_hex(0x1E3F73), 0);
    lv_obj_set_style_bg_grad_color(glow_arc, lv_color_hex(0x0B1930), 0);
    lv_obj_set_style_bg_grad_dir(glow_arc, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_opa(glow_arc, LV_OPA_40, 0);
    lv_obj_set_style_border_width(glow_arc, 0, 0);
    lv_obj_clear_flag(glow_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(glow_arc, LV_OBJ_FLAG_SCROLLABLE);
}

static void _desktop_build_status_bar(Desktop* self) {
    self->title_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->title_label, 12, 8);
    lv_obj_set_style_text_font(self->title_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->title_label, lv_color_hex(0xBCC8D8), 0);
    lv_label_set_text(self->title_label, "ESP32-S3");

    self->wifi_icon_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->wifi_icon_label, 218, 6);
    lv_obj_set_style_text_font(self->wifi_icon_label, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(self->wifi_icon_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->wifi_icon_label, MATERIAL_SYMBOLS_WIFI);

    self->bt_icon_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->bt_icon_label, 238, 6);
    lv_obj_set_style_text_font(self->bt_icon_label, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(self->bt_icon_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->bt_icon_label, MATERIAL_SYMBOLS_BLUETOOTH);

    self->bat_percent_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->bat_percent_label, 258, 8);
    lv_obj_set_style_text_font(self->bat_percent_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->bat_percent_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->bat_percent_label, "100%");

    self->bat_icon_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->bat_icon_label, 292, 6);
    lv_obj_set_style_text_font(self->bat_icon_label, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(self->bat_icon_label, lv_color_hex(0x7DEF94), 0);
    lv_label_set_text(self->bat_icon_label, MATERIAL_SYMBOLS_BATTERY_ANDROID_FRAME_FULL);
}

static void _desktop_build_header(Desktop* self) {
    self->clock_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->clock_label, 14, 24);
    lv_obj_set_style_text_font(self->clock_label, &lv_font_montserrat_38, 0);
    lv_obj_set_style_text_color(self->clock_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->clock_label, "10:28");

    self->date_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->date_label, 16, 65);
    lv_obj_set_style_text_font(self->date_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->date_label, lv_color_hex(0xD0DAE8), 0);
    lv_label_set_text(self->date_label, "Fri, Nov 27, 2026");

    self->tagline_top_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->tagline_top_label, 252, 34);
    lv_obj_set_style_text_font(self->tagline_top_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->tagline_top_label, lv_color_hex(0x8FA3BF), 0);
    lv_label_set_text(self->tagline_top_label, "Make");

    self->tagline_bottom_label = lv_label_create(self->screen);
    lv_obj_set_pos(self->tagline_bottom_label, 230, 50);
    lv_obj_set_style_text_font(self->tagline_bottom_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->tagline_bottom_label, lv_color_hex(0xB0C2DA), 0);
    lv_label_set_text(self->tagline_bottom_label, "Ideas Real");

    self->tagline_line = lv_obj_create(self->screen);
    lv_obj_set_size(self->tagline_line, 24, 2);
    lv_obj_set_pos(self->tagline_line, 256, 68);
    lv_obj_set_style_radius(self->tagline_line, 1, 0);
    lv_obj_set_style_bg_color(self->tagline_line, lv_color_hex(0x5E789D), 0);
    lv_obj_set_style_bg_opa(self->tagline_line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->tagline_line, 0, 0);
}

static void _desktop_build_camera_card(Desktop* self) {
    self->camera_card = lv_obj_create(self->screen);
    lv_obj_set_pos(self->camera_card, 14, 86);
    lv_obj_set_size(self->camera_card, 202, 167);
    lv_obj_set_style_radius(self->camera_card, 14, 0);
    lv_obj_set_style_bg_color(self->camera_card, lv_color_hex(0x182436), 0);
    lv_obj_set_style_bg_grad_color(self->camera_card, lv_color_hex(0x0E1622), 0);
    lv_obj_set_style_bg_grad_dir(self->camera_card, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(self->camera_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->camera_card, 1, 0);
    lv_obj_set_style_border_color(self->camera_card, lv_color_hex(0x4A607A), 0);
    lv_obj_set_style_pad_all(self->camera_card, 0, 0);
    lv_obj_set_scrollbar_mode(self->camera_card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(self->camera_card, LV_OBJ_FLAG_SCROLLABLE);

    png_init_buffer(&self->card_image_buf);
    self->camera_preview_img = lv_image_create(self->camera_card);
    lv_obj_set_pos(self->camera_preview_img, 2, 26);

    self->camera_icon_label = lv_label_create(self->camera_card);
    lv_obj_set_pos(self->camera_icon_label, 8, 5);
    lv_obj_set_style_text_font(self->camera_icon_label, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(self->camera_icon_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->camera_icon_label, MATERIAL_SYMBOLS_PHOTO_CAMERA);

    self->camera_title_label = lv_label_create(self->camera_card);
    lv_obj_set_pos(self->camera_title_label, 28, 6);
    lv_obj_set_style_text_font(self->camera_title_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->camera_title_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->camera_title_label, "Camera");

    self->camera_live_dot = lv_obj_create(self->camera_card);
    lv_obj_set_size(self->camera_live_dot, 7, 7);
    lv_obj_set_pos(self->camera_live_dot, 154, 10);
    lv_obj_set_style_radius(self->camera_live_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(self->camera_live_dot, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_style_bg_opa(self->camera_live_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->camera_live_dot, 0, 0);

    self->camera_live_label = lv_label_create(self->camera_card);
    lv_obj_set_width(self->camera_live_label, 62);
    lv_obj_set_pos(self->camera_live_label, 132, 6);
    lv_obj_set_style_text_align(self->camera_live_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(self->camera_live_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->camera_live_label, lv_color_hex(0xE2EBF8), 0);
    lv_label_set_text(self->camera_live_label, "Live");

    self->camera_hint_label = lv_label_create(self->camera_card);
    lv_obj_set_pos(self->camera_hint_label, 10, 143);
    lv_obj_set_style_text_font(self->camera_hint_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->camera_hint_label, lv_color_hex(0xD8E2F0), 0);
    lv_label_set_text(self->camera_hint_label, "Tap to capture");

    self->camera_capture_btn = lv_btn_create(self->camera_card);
    lv_obj_set_size(self->camera_capture_btn, 22, 22);
    lv_obj_set_pos(self->camera_capture_btn, 170, 139);
    lv_obj_set_style_radius(self->camera_capture_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(self->camera_capture_btn, lv_color_hex(0x243246), 0);
    lv_obj_set_style_bg_opa(self->camera_capture_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->camera_capture_btn, 1, 0);
    lv_obj_set_style_border_color(self->camera_capture_btn, lv_color_hex(0x5A708E), 0);
    lv_obj_set_style_pad_all(self->camera_capture_btn, 0, 0);
    lv_obj_add_event_cb(self->camera_capture_btn, _desktop_open_camera, LV_EVENT_CLICKED, self);

    lv_obj_t* arrow_lbl = lv_label_create(self->camera_capture_btn);
    lv_obj_set_style_text_font(arrow_lbl, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(arrow_lbl, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(arrow_lbl, MATERIAL_SYMBOLS_KEYBOARD_ARROW_RIGHT);
    lv_obj_center(arrow_lbl);
}

static void _desktop_build_weather_card(Desktop* self) {
    self->weather_card = lv_obj_create(self->screen);
    lv_obj_set_pos(self->weather_card, 224, 86);
    lv_obj_set_size(self->weather_card, 82, 84);
    lv_obj_set_style_radius(self->weather_card, 14, 0);
    lv_obj_set_style_bg_color(self->weather_card, lv_color_hex(0x23447A), 0);
    lv_obj_set_style_bg_grad_color(self->weather_card, lv_color_hex(0x48638C), 0);
    lv_obj_set_style_bg_grad_dir(self->weather_card, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(self->weather_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->weather_card, 1, 0);
    lv_obj_set_style_border_color(self->weather_card, lv_color_hex(0x5576A8), 0);
    lv_obj_set_style_pad_all(self->weather_card, 0, 0);
    lv_obj_set_scrollbar_mode(self->weather_card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(self->weather_card, LV_OBJ_FLAG_SCROLLABLE);

    self->weather_sun = lv_obj_create(self->weather_card);
    lv_obj_set_size(self->weather_sun, 14, 14);
    lv_obj_set_pos(self->weather_sun, 28, 6);
    lv_obj_set_style_radius(self->weather_sun, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(self->weather_sun, lv_color_hex(0xFFC83D), 0);
    lv_obj_set_style_bg_opa(self->weather_sun, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->weather_sun, 0, 0);

    self->weather_cloud_label = lv_label_create(self->weather_card);
    lv_obj_set_pos(self->weather_cloud_label, 36, 7);
    lv_obj_set_style_text_font(self->weather_cloud_label, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(self->weather_cloud_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->weather_cloud_label, MATERIAL_SYMBOLS_BRIGHTNESS_6);

    self->weather_temp_label = lv_label_create(self->weather_card);
    lv_obj_set_width(self->weather_temp_label, 80);
    lv_obj_set_pos(self->weather_temp_label, 0, 23);
    lv_obj_set_style_text_align(self->weather_temp_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(self->weather_temp_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(self->weather_temp_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->weather_temp_label, "22°C");

    self->weather_city_label = lv_label_create(self->weather_card);
    lv_obj_set_width(self->weather_city_label, 80);
    lv_obj_set_pos(self->weather_city_label, 0, 48);
    lv_obj_set_style_text_align(self->weather_city_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(self->weather_city_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->weather_city_label, lv_color_hex(0xE8F0FC), 0);
    lv_label_set_text(self->weather_city_label, "Dongguan");

    self->weather_range_label = lv_label_create(self->weather_card);
    lv_obj_set_width(self->weather_range_label, 80);
    lv_obj_set_pos(self->weather_range_label, 0, 64);
    lv_obj_set_style_text_align(self->weather_range_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(self->weather_range_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->weather_range_label, lv_color_hex(0xB8CBE4), 0);
    lv_label_set_text(self->weather_range_label, "18° - 26°");
}

static void _desktop_build_printer_card(Desktop* self) {
    self->printer_card = lv_obj_create(self->screen);
    lv_obj_set_pos(self->printer_card, 224, 176);
    lv_obj_set_size(self->printer_card, 82, 77);
    lv_obj_set_style_radius(self->printer_card, 14, 0);
    lv_obj_set_style_bg_color(self->printer_card, lv_color_hex(0x16202E), 0);
    lv_obj_set_style_bg_grad_color(self->printer_card, lv_color_hex(0x0C131D), 0);
    lv_obj_set_style_bg_grad_dir(self->printer_card, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(self->printer_card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->printer_card, 1, 0);
    lv_obj_set_style_border_color(self->printer_card, lv_color_hex(0x2D3C50), 0);
    lv_obj_set_style_pad_all(self->printer_card, 0, 0);
    lv_obj_set_scrollbar_mode(self->printer_card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(self->printer_card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* prt_icon = lv_label_create(self->printer_card);
    lv_obj_set_pos(prt_icon, 8, 5);
    lv_obj_set_style_text_font(prt_icon, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(prt_icon, lv_color_hex(0xD8E2F0), 0);
    lv_label_set_text(prt_icon, MATERIAL_SYMBOLS_EDIT_SQUARE);

    self->printer_title_label = lv_label_create(self->printer_card);
    lv_obj_set_pos(self->printer_title_label, 27, 6);
    lv_obj_set_style_text_font(self->printer_title_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->printer_title_label, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(self->printer_title_label, "Printer");

    self->printer_status_dot = lv_obj_create(self->printer_card);
    lv_obj_set_size(self->printer_status_dot, 6, 6);
    lv_obj_set_pos(self->printer_status_dot, 10, 28);
    lv_obj_set_style_radius(self->printer_status_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(self->printer_status_dot, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_style_bg_opa(self->printer_status_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->printer_status_dot, 0, 0);

    self->printer_status_label = lv_label_create(self->printer_card);
    lv_obj_set_pos(self->printer_status_label, 20, 24);
    lv_obj_set_style_text_font(self->printer_status_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->printer_status_label, lv_color_hex(0xE8F0FC), 0);
    lv_label_set_text(self->printer_status_label, "Ready");

    self->printer_paper_label = lv_label_create(self->printer_card);
    lv_obj_set_pos(self->printer_paper_label, 8, 42);
    lv_obj_set_style_text_font(self->printer_paper_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->printer_paper_label, lv_color_hex(0x9CB0C9), 0);
    lv_label_set_text(self->printer_paper_label, "Paper: OK");

    self->printer_temp_label = lv_label_create(self->printer_card);
    lv_obj_set_pos(self->printer_temp_label, 8, 57);
    lv_obj_set_style_text_font(self->printer_temp_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->printer_temp_label, lv_color_hex(0x9CB0C9), 0);
    lv_label_set_text(self->printer_temp_label, "Temp: 42°C");
}

static void _desktop_build_app_grid(Desktop* self) {
    const int32_t start_x = 16;
    const int32_t step_x = 77;
    const int32_t row_y[DESKTOP_GRID_ROWS] = {264, 338};
    const int32_t btn_w = 56;
    const int32_t btn_h = 48;

    for (uint8_t i = 0; i < DESKTOP_APP_COUNT; ++i) {
        uint8_t row = i / DESKTOP_GRID_COLS;
        uint8_t col = i % DESKTOP_GRID_COLS;
        int32_t bx = start_x + col * step_x;
        int32_t by = row_y[row];

        lv_obj_t* btn = lv_btn_create(self->screen);
        lv_obj_set_pos(btn, bx, by);
        lv_obj_set_size(btn, btn_w, btn_h);
        lv_obj_set_style_radius(btn, 13, 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(kDesktopApps[i].grad_top_hex), 0);
        lv_obj_set_style_bg_grad_color(btn, lv_color_hex(kDesktopApps[i].grad_bottom_hex), 0);
        lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_opa(btn, LV_OPA_30, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 0, 0);

        lv_obj_t* icon_lbl = lv_label_create(btn);
        lv_obj_set_style_text_font(icon_lbl, &font_material_symbols_30_4, 0);
        lv_obj_set_style_text_color(icon_lbl, lv_color_hex(kDesktopApps[i].icon_color_hex), 0);
        lv_label_set_text(icon_lbl, kDesktopApps[i].icon_utf8);
        lv_obj_center(icon_lbl);

        lv_obj_add_event_cb(btn, _desktop_on_app_click, LV_EVENT_CLICKED, self);

        lv_obj_t* title_lbl = lv_label_create(self->screen);
        lv_obj_set_width(title_lbl, 74);
        lv_obj_set_pos(title_lbl, bx - 9, by + btn_h + 4);
        lv_obj_set_style_text_align(title_lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(title_lbl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(title_lbl, lv_color_hex(0xE8F0FC), 0);
        lv_label_set_text(title_lbl, kDesktopApps[i].title);

        self->app_btn[i] = btn;
        self->app_icon_label[i] = icon_lbl;
        self->app_title_label[i] = title_lbl;
    }
}

static void _desktop_build_bottom_pill(Desktop* self) {
    self->bottom_pill = lv_obj_create(self->screen);
    lv_obj_set_pos(self->bottom_pill, 14, 426);
    lv_obj_set_size(self->bottom_pill, 292, 34);
    lv_obj_set_style_radius(self->bottom_pill, 17, 0);
    lv_obj_set_style_bg_color(self->bottom_pill, lv_color_hex(0x252F42), 0);
    lv_obj_set_style_bg_grad_color(self->bottom_pill, lv_color_hex(0x161E2C), 0);
    lv_obj_set_style_bg_grad_dir(self->bottom_pill, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(self->bottom_pill, LV_OPA_90, 0);
    lv_obj_set_style_border_width(self->bottom_pill, 1, 0);
    lv_obj_set_style_border_color(self->bottom_pill, lv_color_hex(0x3B4B64), 0);
    lv_obj_set_style_pad_all(self->bottom_pill, 0, 0);
    lv_obj_set_scrollbar_mode(self->bottom_pill, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(self->bottom_pill, LV_OBJ_FLAG_SCROLLABLE);

    self->bottom_pill_label = lv_label_create(self->bottom_pill);
    lv_obj_set_style_text_font(self->bottom_pill_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(self->bottom_pill_label, lv_color_hex(0xC5D2E6), 0);
    lv_label_set_text(self->bottom_pill_label, "Small Device  Big Possibilities");
    lv_obj_center(self->bottom_pill_label);

    self->bottom_indicator = lv_obj_create(self->screen);
    lv_obj_set_size(self->bottom_indicator, 68, 2);
    lv_obj_set_pos(self->bottom_indicator, (DISPLAY_WIDTH - 68) / 2, 468);
    lv_obj_set_style_radius(self->bottom_indicator, 1, 0);
    lv_obj_set_style_bg_color(self->bottom_indicator, lv_color_hex(0x4E607A), 0);
    lv_obj_set_style_bg_opa(self->bottom_indicator, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(self->bottom_indicator, 0, 0);
}

static void _desktop_update_app_selection(Desktop* self) {
    for (uint8_t i = 0; i < DESKTOP_APP_COUNT; ++i) {
        if (self->app_btn[i] == NULL) {
            continue;
        }
        if (i == self->selected_app_index) {
            lv_obj_set_style_border_width(self->app_btn[i], 2, 0);
            lv_obj_set_style_border_color(self->app_btn[i], lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_opa(self->app_btn[i], LV_OPA_COVER, 0);
            lv_obj_set_style_text_color(self->app_title_label[i], lv_color_hex(0xFFE055), 0);
        } else {
            lv_obj_set_style_border_width(self->app_btn[i], 1, 0);
            lv_obj_set_style_border_color(self->app_btn[i], lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_opa(self->app_btn[i], LV_OPA_30, 0);
            lv_obj_set_style_text_color(self->app_title_label[i], lv_color_hex(0xE8F0FC), 0);
        }
    }
}

static void _desktop_on_button_event(void* context, esp_event_base_t base, int32_t event_id, void* data) {
    (void)base;
    (void)event_id;
    if (data == NULL) {
        ESP_LOGW(TAG, "Received a button event without a payload");
        return;
    }

    const ButtonEvent* event = data;
    Desktop* self = context;
    if (xQueueSend(self->button_events, event, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Desktop button queue is full");
    }
}

static void _desktop_open_camera(lv_event_t* event) {
    Desktop* self = lv_event_get_user_data(event);
    if (self->selected_app_index == kDesktopAppCamera) {
        camera_open_app(&self->camera_app, self->screen);
    }
}

static void _desktop_tick_ui(Desktop* self) {
    ButtonEvent event;
    if (xQueueReceive(self->button_events, &event, 0) == pdTRUE) {
        if (camera_is_open(&self->camera_app)) {
            camera_handle_button(&self->camera_app, &event);
        } else if (event.action == kBtnHold && self->selected_app_index == kDesktopAppCamera) {
            camera_open_app(&self->camera_app, self->screen);
        } else if (event.action == kBtnClick) {
            switch (event.button) {
                case kBtnUp: {
                    int next = self->selected_app_index <= 0 ? (int)DESKTOP_APP_COUNT - 1 : self->selected_app_index - 1;
                    desktop_select_app(self, next);
                    break;
                }
                case kBtnDown: {
                    int next = (self->selected_app_index < 0 || self->selected_app_index >= (int)DESKTOP_APP_COUNT - 1) ? 0 : self->selected_app_index + 1;
                    desktop_select_app(self, next);
                    break;
                }
            }
        }
    }
    if (camera_is_open(&self->camera_app)) {
        camera_update_view(&self->camera_app);
    }

    self->tick_acc_ms += DESKTOP_TIMER_PERIOD_MS;
    if (self->tick_acc_ms >= 1000) {
        self->tick_acc_ms = 0;

        time_t now = 0;
        struct tm timeinfo = {0};
        time(&now);
        localtime_r(&now, &timeinfo);
        if (timeinfo.tm_year >= (2025 - 1900)) {
            char time_buf[16];
            char date_buf[32];
            snprintf(time_buf, sizeof(time_buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
            strftime(date_buf, sizeof(date_buf), "%a, %b %d, %Y", &timeinfo);
            lv_label_set_text(self->clock_label, time_buf);
            lv_label_set_text(self->date_label, date_buf);
        }
    }
}

void desktop_set_app_callback(Desktop* self, DesktopAppActivateCallback cb, void* user_ctx) {
    self->app_cb = cb;
    self->app_cb_ctx = user_ctx;
}

static void _desktop_update_feature_card(Desktop* self, int app_index) {
    int idx = app_index >= 0 && app_index < (int)DESKTOP_APP_COUNT ? app_index : kDesktopAppCamera;
    const DesktopAppItem* item = &kDesktopApps[idx];

    if (self->camera_icon_label != NULL) {
        lv_label_set_text(self->camera_icon_label, item->icon_utf8);
    }
    if (self->camera_title_label != NULL) {
        lv_label_set_text(self->camera_title_label, item->card_title);
    }
    if (self->camera_live_dot != NULL) {
        lv_obj_set_style_bg_color(self->camera_live_dot, lv_color_hex(item->card_status_dot_hex), 0);
        size_t status_len = strlen(item->card_status_text);
        int32_t dot_x = 186 - (int32_t)status_len * 7;
        if (dot_x < 118) {
            dot_x = 118;
        }
        lv_obj_set_pos(self->camera_live_dot, dot_x, 10);
    }
    if (self->camera_live_label != NULL) {
        lv_label_set_text(self->camera_live_label, item->card_status_text);
    }
    if (self->camera_hint_label != NULL) {
        lv_label_set_text(self->camera_hint_label, item->card_description);
    }

    if (self->camera_preview_img != NULL && item->card_png_asset != NULL) {
        if (png_decode_asset_rgb565(item->card_png_asset, &self->card_image_buf) == ESP_OK) {
            lv_image_set_src(self->camera_preview_img, &self->card_image_buf.lv_dsc);
            lv_obj_invalidate(self->camera_preview_img);
        }
    }
}

void desktop_select_app(Desktop* self, int app_index) {
    if (app_index < -1 || app_index >= (int)DESKTOP_APP_COUNT) {
        return;
    }
    self->selected_app_index = app_index;
    _desktop_update_app_selection(self);
    _desktop_update_feature_card(self, self->selected_app_index);

    if (self->selected_app_index >= 0 && self->bottom_pill_label != NULL) {
        const DesktopAppItem* item = &kDesktopApps[self->selected_app_index];
        char buf[64];
        snprintf(buf, sizeof(buf), "%s: %s", item->title, item->card_description);
        lv_label_set_text(self->bottom_pill_label, buf);
    }

    if (self->selected_app_index >= 0 && self->app_cb != NULL) {
        self->app_cb(kDesktopApps[self->selected_app_index].id, self->app_cb_ctx);
    }
}

void desktop_set_clock_date(Desktop* self, const char* time_str, const char* date_str) {
    if (!self->initialized) {
        return;
    }
    lvgl_port_lock(0);
    if (time_str != NULL && self->clock_label != NULL) {
        lv_label_set_text(self->clock_label, time_str);
    }
    if (date_str != NULL && self->date_label != NULL) {
        lv_label_set_text(self->date_label, date_str);
    }
    lvgl_port_unlock();
}

void desktop_set_system_status(Desktop* self, uint8_t battery_percent, bool wifi_connected, bool bt_connected) {
    if (!self->initialized) {
        return;
    }
    if (battery_percent > 100) {
        battery_percent = 100;
    }

    lvgl_port_lock(0);
    if (self->bat_percent_label != NULL) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%u%%", (unsigned)battery_percent);
        lv_label_set_text(self->bat_percent_label, buf);
    }
    if (self->wifi_icon_label != NULL) {
        lv_label_set_text(self->wifi_icon_label, wifi_connected ? MATERIAL_SYMBOLS_WIFI : MATERIAL_SYMBOLS_WIFI_OFF);
    }
    if (self->bt_icon_label != NULL) {
        lv_obj_set_style_text_opa(self->bt_icon_label, bt_connected ? LV_OPA_COVER : LV_OPA_40, 0);
    }
    lvgl_port_unlock();
}

void desktop_set_weather_info(Desktop* self, int temp_c, const char* city, int min_c, int max_c) {
    if (!self->initialized) {
        return;
    }
    lvgl_port_lock(0);
    if (self->weather_temp_label != NULL) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d°C", temp_c);
        lv_label_set_text(self->weather_temp_label, buf);
    }
    if (city != NULL && self->weather_city_label != NULL) {
        lv_label_set_text(self->weather_city_label, city);
    }
    if (self->weather_range_label != NULL) {
        char buf[24];
        snprintf(buf, sizeof(buf), "%d° - %d°", min_c, max_c);
        lv_label_set_text(self->weather_range_label, buf);
    }
    lvgl_port_unlock();
}

void desktop_set_printer_info(Desktop* self, bool ready, bool paper_ok, int temp_c) {
    if (!self->initialized) {
        return;
    }
    lvgl_port_lock(0);
    if (self->printer_status_dot != NULL) {
        lv_obj_set_style_bg_color(self->printer_status_dot, lv_color_hex(ready ? 0x2ECC71 : 0xE74C3C), 0);
    }
    if (self->printer_status_label != NULL) {
        lv_label_set_text(self->printer_status_label, ready ? "Ready" : "Busy");
    }
    if (self->printer_paper_label != NULL) {
        lv_label_set_text(self->printer_paper_label, paper_ok ? "Paper: OK" : "Paper: Out");
    }
    if (self->printer_temp_label != NULL) {
        char buf[24];
        snprintf(buf, sizeof(buf), "Temp: %d°C", temp_c);
        lv_label_set_text(self->printer_temp_label, buf);
    }
    lvgl_port_unlock();
}

void desktop_set_camera_preview(Desktop* self, const lv_image_dsc_t* img_dsc) {
    if (!self->initialized || img_dsc == NULL || self->camera_preview_img == NULL) {
        return;
    }
    lvgl_port_lock(0);
    lv_image_set_src(self->camera_preview_img, img_dsc);
    lvgl_port_unlock();
}

void desktop_set_bottom_text(Desktop* self, const char* text) {
    if (!self->initialized || text == NULL || self->bottom_pill_label == NULL) {
        return;
    }
    lvgl_port_lock(0);
    lv_label_set_text(self->bottom_pill_label, text);
    lvgl_port_unlock();
}
