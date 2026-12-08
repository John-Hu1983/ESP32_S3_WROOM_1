#include "desktop/desktop.h"
#include "bsp/bsp.h"
#include "config.h"

#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_timer.h>
#include <material_symbols.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define TAG "Desktop"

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
        "Live",
        0x2ECC71,
        "Tap to capture",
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

/**
 * @brief Return the global singleton Desktop instance.
 */
Desktop& Desktop::GetInstance() {
    static Desktop instance;
    return instance;
}

/**
 * @brief Static LVGL timer callback forwarding to HandlePeriodicTick.
 */
void Desktop::LvglTimerCallback(lv_timer_t* timer) {
    Desktop* self = static_cast<Desktop*>(lv_timer_get_user_data(timer));
    if (self != nullptr) {
        self->HandlePeriodicTick();
    }
}

/**
 * @brief Static LVGL button click callback for the 8 app grid tiles.
 */
void Desktop::LvglAppBtnClickCallback(lv_event_t* event) {
    intptr_t idx = reinterpret_cast<intptr_t>(lv_event_get_user_data(event));
    Desktop::GetInstance().SelectApp(static_cast<int>(idx));
}

/**
 * @brief Initialize and render the Desktop control center on the active LVGL display.
 */
esp_err_t Desktop::Initialize() {
    if (initialized_) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initializing Desktop Control Center (320x480)");

    lvgl_port_lock(0);

    screen_ = lv_obj_create(nullptr);
    lv_obj_set_size(screen_, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_obj_set_scrollbar_mode(screen_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(screen_, LV_OBJ_FLAG_SCROLLABLE);

    BuildBackground();
    BuildTopStatusBar();
    BuildClockAndHeader();
    BuildCameraCard();
    BuildWeatherCard();
    BuildPrinterCard();
    BuildAppGrid();
    BuildBottomPill();

    SelectApp(kDesktopAppCamera);

    lv_screen_load(screen_);

    ui_timer_ = lv_timer_create(LvglTimerCallback, DESKTOP_TIMER_PERIOD_MS, this);

    lvgl_port_unlock();

    initialized_ = true;
    return ESP_OK;
}

/**
 * @brief Build the layered dark navy background and decorative glow arcs.
 */
void Desktop::BuildBackground() {
    lv_obj_set_style_bg_color(screen_, lv_color_hex(0x0A162B), 0);
    lv_obj_set_style_bg_grad_color(screen_, lv_color_hex(0x050911), 0);
    lv_obj_set_style_bg_grad_dir(screen_, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(screen_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(screen_, 0, 0);
    lv_obj_set_style_pad_all(screen_, 0, 0);

    // Decorative diagonal translucent glow shape in upper-middle background
    lv_obj_t* glow_arc = lv_obj_create(screen_);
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

/**
 * @brief Build the top status bar (ESP32-S3, Wi-Fi, Bluetooth, Battery).
 */
void Desktop::BuildTopStatusBar() {
    title_label_ = lv_label_create(screen_);
    lv_obj_set_pos(title_label_, 12, 8);
    lv_obj_set_style_text_font(title_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(title_label_, lv_color_hex(0xBCC8D8), 0);
    lv_label_set_text(title_label_, "ESP32-S3");

    wifi_icon_label_ = lv_label_create(screen_);
    lv_obj_set_pos(wifi_icon_label_, 218, 6);
    lv_obj_set_style_text_font(wifi_icon_label_, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(wifi_icon_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(wifi_icon_label_, MATERIAL_SYMBOLS_WIFI);

    bt_icon_label_ = lv_label_create(screen_);
    lv_obj_set_pos(bt_icon_label_, 238, 6);
    lv_obj_set_style_text_font(bt_icon_label_, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(bt_icon_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(bt_icon_label_, MATERIAL_SYMBOLS_BLUETOOTH);

    bat_percent_label_ = lv_label_create(screen_);
    lv_obj_set_pos(bat_percent_label_, 258, 8);
    lv_obj_set_style_text_font(bat_percent_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(bat_percent_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(bat_percent_label_, "100%");

    bat_icon_label_ = lv_label_create(screen_);
    lv_obj_set_pos(bat_icon_label_, 292, 6);
    lv_obj_set_style_text_font(bat_icon_label_, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(bat_icon_label_, lv_color_hex(0x7DEF94), 0);
    lv_label_set_text(bat_icon_label_, MATERIAL_SYMBOLS_BATTERY_ANDROID_FRAME_FULL);
}

/**
 * @brief Build the large clock, date, and "Make Ideas Real" header area.
 */
void Desktop::BuildClockAndHeader() {
    clock_label_ = lv_label_create(screen_);
    lv_obj_set_pos(clock_label_, 14, 24);
    lv_obj_set_style_text_font(clock_label_, &lv_font_montserrat_38, 0);
    lv_obj_set_style_text_color(clock_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(clock_label_, "10:28");

    date_label_ = lv_label_create(screen_);
    lv_obj_set_pos(date_label_, 16, 65);
    lv_obj_set_style_text_font(date_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(date_label_, lv_color_hex(0xD0DAE8), 0);
    lv_label_set_text(date_label_, "Fri, Nov 27, 2026");

    tagline_top_label_ = lv_label_create(screen_);
    lv_obj_set_pos(tagline_top_label_, 252, 34);
    lv_obj_set_style_text_font(tagline_top_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(tagline_top_label_, lv_color_hex(0x8FA3BF), 0);
    lv_label_set_text(tagline_top_label_, "Make");

    tagline_bottom_label_ = lv_label_create(screen_);
    lv_obj_set_pos(tagline_bottom_label_, 230, 50);
    lv_obj_set_style_text_font(tagline_bottom_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(tagline_bottom_label_, lv_color_hex(0xB0C2DA), 0);
    lv_label_set_text(tagline_bottom_label_, "Ideas Real");

    tagline_line_ = lv_obj_create(screen_);
    lv_obj_set_size(tagline_line_, 24, 2);
    lv_obj_set_pos(tagline_line_, 256, 68);
    lv_obj_set_style_radius(tagline_line_, 1, 0);
    lv_obj_set_style_bg_color(tagline_line_, lv_color_hex(0x5E789D), 0);
    lv_obj_set_style_bg_opa(tagline_line_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(tagline_line_, 0, 0);
}

/**
 * @brief Build the Camera Live preview card and its interactive overlay controls.
 */
void Desktop::BuildCameraCard() {
    camera_card_ = lv_obj_create(screen_);
    lv_obj_set_pos(camera_card_, 14, 86);
    lv_obj_set_size(camera_card_, 202, 167);
    lv_obj_set_style_radius(camera_card_, 14, 0);
    lv_obj_set_style_bg_color(camera_card_, lv_color_hex(0x182436), 0);
    lv_obj_set_style_bg_grad_color(camera_card_, lv_color_hex(0x0E1622), 0);
    lv_obj_set_style_bg_grad_dir(camera_card_, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(camera_card_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(camera_card_, 1, 0);
    lv_obj_set_style_border_color(camera_card_, lv_color_hex(0x4A607A), 0);
    lv_obj_set_style_pad_all(camera_card_, 0, 0);
    lv_obj_set_scrollbar_mode(camera_card_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(camera_card_, LV_OBJ_FLAG_SCROLLABLE);

    // Center preview image widget (196x110) decoded from assets partition
    PngDecoder::InitImageBuffer(&card_image_buf_);
    camera_preview_img_ = lv_image_create(camera_card_);
    lv_obj_set_pos(camera_preview_img_, 2, 26);

    // Top overlay bar inside Camera card
    camera_icon_label_ = lv_label_create(camera_card_);
    lv_obj_set_pos(camera_icon_label_, 8, 5);
    lv_obj_set_style_text_font(camera_icon_label_, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(camera_icon_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(camera_icon_label_, MATERIAL_SYMBOLS_PHOTO_CAMERA);

    camera_title_label_ = lv_label_create(camera_card_);
    lv_obj_set_pos(camera_title_label_, 28, 6);
    lv_obj_set_style_text_font(camera_title_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(camera_title_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(camera_title_label_, "Camera");

    camera_live_dot_ = lv_obj_create(camera_card_);
    lv_obj_set_size(camera_live_dot_, 7, 7);
    lv_obj_set_pos(camera_live_dot_, 154, 10);
    lv_obj_set_style_radius(camera_live_dot_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(camera_live_dot_, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_style_bg_opa(camera_live_dot_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(camera_live_dot_, 0, 0);

    camera_live_label_ = lv_label_create(camera_card_);
    lv_obj_set_width(camera_live_label_, 62);
    lv_obj_set_pos(camera_live_label_, 132, 6);
    lv_obj_set_style_text_align(camera_live_label_, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(camera_live_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(camera_live_label_, lv_color_hex(0xE2EBF8), 0);
    lv_label_set_text(camera_live_label_, "Live");

    // Bottom overlay bar inside Camera card
    camera_hint_label_ = lv_label_create(camera_card_);
    lv_obj_set_pos(camera_hint_label_, 10, 143);
    lv_obj_set_style_text_font(camera_hint_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(camera_hint_label_, lv_color_hex(0xD8E2F0), 0);
    lv_label_set_text(camera_hint_label_, "Tap to capture");

    camera_capture_btn_ = lv_btn_create(camera_card_);
    lv_obj_set_size(camera_capture_btn_, 22, 22);
    lv_obj_set_pos(camera_capture_btn_, 170, 139);
    lv_obj_set_style_radius(camera_capture_btn_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(camera_capture_btn_, lv_color_hex(0x243246), 0);
    lv_obj_set_style_bg_opa(camera_capture_btn_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(camera_capture_btn_, 1, 0);
    lv_obj_set_style_border_color(camera_capture_btn_, lv_color_hex(0x5A708E), 0);
    lv_obj_set_style_pad_all(camera_capture_btn_, 0, 0);

    lv_obj_t* arrow_lbl = lv_label_create(camera_capture_btn_);
    lv_obj_set_style_text_font(arrow_lbl, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(arrow_lbl, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(arrow_lbl, MATERIAL_SYMBOLS_KEYBOARD_ARROW_RIGHT);
    lv_obj_center(arrow_lbl);
}

/**
 * @brief Build the Weather card widget (icon, temperature, city, range).
 */
void Desktop::BuildWeatherCard() {
    weather_card_ = lv_obj_create(screen_);
    lv_obj_set_pos(weather_card_, 224, 86);
    lv_obj_set_size(weather_card_, 82, 84);
    lv_obj_set_style_radius(weather_card_, 14, 0);
    lv_obj_set_style_bg_color(weather_card_, lv_color_hex(0x23447A), 0);
    lv_obj_set_style_bg_grad_color(weather_card_, lv_color_hex(0x48638C), 0);
    lv_obj_set_style_bg_grad_dir(weather_card_, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(weather_card_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(weather_card_, 1, 0);
    lv_obj_set_style_border_color(weather_card_, lv_color_hex(0x5576A8), 0);
    lv_obj_set_style_pad_all(weather_card_, 0, 0);
    lv_obj_set_scrollbar_mode(weather_card_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(weather_card_, LV_OBJ_FLAG_SCROLLABLE);

    // Sun circle + cloud overlay icon
    weather_sun_ = lv_obj_create(weather_card_);
    lv_obj_set_size(weather_sun_, 14, 14);
    lv_obj_set_pos(weather_sun_, 28, 6);
    lv_obj_set_style_radius(weather_sun_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(weather_sun_, lv_color_hex(0xFFC83D), 0);
    lv_obj_set_style_bg_opa(weather_sun_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(weather_sun_, 0, 0);

    weather_cloud_label_ = lv_label_create(weather_card_);
    lv_obj_set_pos(weather_cloud_label_, 36, 7);
    lv_obj_set_style_text_font(weather_cloud_label_, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(weather_cloud_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(weather_cloud_label_, MATERIAL_SYMBOLS_BRIGHTNESS_6);

    weather_temp_label_ = lv_label_create(weather_card_);
    lv_obj_set_width(weather_temp_label_, 80);
    lv_obj_set_pos(weather_temp_label_, 0, 23);
    lv_obj_set_style_text_align(weather_temp_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(weather_temp_label_, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(weather_temp_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(weather_temp_label_, "22°C");

    weather_city_label_ = lv_label_create(weather_card_);
    lv_obj_set_width(weather_city_label_, 80);
    lv_obj_set_pos(weather_city_label_, 0, 48);
    lv_obj_set_style_text_align(weather_city_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(weather_city_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(weather_city_label_, lv_color_hex(0xE8F0FC), 0);
    lv_label_set_text(weather_city_label_, "Dongguan");

    weather_range_label_ = lv_label_create(weather_card_);
    lv_obj_set_width(weather_range_label_, 80);
    lv_obj_set_pos(weather_range_label_, 0, 64);
    lv_obj_set_style_text_align(weather_range_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(weather_range_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(weather_range_label_, lv_color_hex(0xB8CBE4), 0);
    lv_label_set_text(weather_range_label_, "18° - 26°");
}

/**
 * @brief Build the Printer status card widget (status dot, paper, temperature).
 */
void Desktop::BuildPrinterCard() {
    printer_card_ = lv_obj_create(screen_);
    lv_obj_set_pos(printer_card_, 224, 176);
    lv_obj_set_size(printer_card_, 82, 77);
    lv_obj_set_style_radius(printer_card_, 14, 0);
    lv_obj_set_style_bg_color(printer_card_, lv_color_hex(0x16202E), 0);
    lv_obj_set_style_bg_grad_color(printer_card_, lv_color_hex(0x0C131D), 0);
    lv_obj_set_style_bg_grad_dir(printer_card_, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(printer_card_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(printer_card_, 1, 0);
    lv_obj_set_style_border_color(printer_card_, lv_color_hex(0x2D3C50), 0);
    lv_obj_set_style_pad_all(printer_card_, 0, 0);
    lv_obj_set_scrollbar_mode(printer_card_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(printer_card_, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* prt_icon = lv_label_create(printer_card_);
    lv_obj_set_pos(prt_icon, 8, 5);
    lv_obj_set_style_text_font(prt_icon, &font_material_symbols_16_4, 0);
    lv_obj_set_style_text_color(prt_icon, lv_color_hex(0xD8E2F0), 0);
    lv_label_set_text(prt_icon, MATERIAL_SYMBOLS_EDIT_SQUARE);

    printer_title_label_ = lv_label_create(printer_card_);
    lv_obj_set_pos(printer_title_label_, 27, 6);
    lv_obj_set_style_text_font(printer_title_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(printer_title_label_, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(printer_title_label_, "Printer");

    printer_status_dot_ = lv_obj_create(printer_card_);
    lv_obj_set_size(printer_status_dot_, 6, 6);
    lv_obj_set_pos(printer_status_dot_, 10, 28);
    lv_obj_set_style_radius(printer_status_dot_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(printer_status_dot_, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_style_bg_opa(printer_status_dot_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(printer_status_dot_, 0, 0);

    printer_status_label_ = lv_label_create(printer_card_);
    lv_obj_set_pos(printer_status_label_, 20, 24);
    lv_obj_set_style_text_font(printer_status_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(printer_status_label_, lv_color_hex(0xE8F0FC), 0);
    lv_label_set_text(printer_status_label_, "Ready");

    printer_paper_label_ = lv_label_create(printer_card_);
    lv_obj_set_pos(printer_paper_label_, 8, 42);
    lv_obj_set_style_text_font(printer_paper_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(printer_paper_label_, lv_color_hex(0x9CB0C9), 0);
    lv_label_set_text(printer_paper_label_, "Paper: OK");

    printer_temp_label_ = lv_label_create(printer_card_);
    lv_obj_set_pos(printer_temp_label_, 8, 57);
    lv_obj_set_style_text_font(printer_temp_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(printer_temp_label_, lv_color_hex(0x9CB0C9), 0);
    lv_label_set_text(printer_temp_label_, "Temp: 42°C");
}

/**
 * @brief Build the 2x4 application icon button grid and labels.
 */
void Desktop::BuildAppGrid() {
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

        lv_obj_t* btn = lv_btn_create(screen_);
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

        lv_obj_add_event_cb(btn, LvglAppBtnClickCallback, LV_EVENT_CLICKED,
                            reinterpret_cast<void*>(static_cast<intptr_t>(i)));

        lv_obj_t* title_lbl = lv_label_create(screen_);
        lv_obj_set_width(title_lbl, 74);
        lv_obj_set_pos(title_lbl, bx - 9, by + btn_h + 4);
        lv_obj_set_style_text_align(title_lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(title_lbl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(title_lbl, lv_color_hex(0xE8F0FC), 0);
        lv_label_set_text(title_lbl, kDesktopApps[i].title);

        app_btn_[i] = btn;
        app_icon_label_[i] = icon_lbl;
        app_title_label_[i] = title_lbl;
    }
}

/**
 * @brief Build the bottom rounded pill bar and home indicator line.
 */
void Desktop::BuildBottomPill() {
    bottom_pill_ = lv_obj_create(screen_);
    lv_obj_set_pos(bottom_pill_, 14, 426);
    lv_obj_set_size(bottom_pill_, 292, 34);
    lv_obj_set_style_radius(bottom_pill_, 17, 0);
    lv_obj_set_style_bg_color(bottom_pill_, lv_color_hex(0x252F42), 0);
    lv_obj_set_style_bg_grad_color(bottom_pill_, lv_color_hex(0x161E2C), 0);
    lv_obj_set_style_bg_grad_dir(bottom_pill_, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(bottom_pill_, LV_OPA_90, 0);
    lv_obj_set_style_border_width(bottom_pill_, 1, 0);
    lv_obj_set_style_border_color(bottom_pill_, lv_color_hex(0x3B4B64), 0);
    lv_obj_set_style_pad_all(bottom_pill_, 0, 0);
    lv_obj_set_scrollbar_mode(bottom_pill_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(bottom_pill_, LV_OBJ_FLAG_SCROLLABLE);

    bottom_pill_label_ = lv_label_create(bottom_pill_);
    lv_obj_set_style_text_font(bottom_pill_label_, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(bottom_pill_label_, lv_color_hex(0xC5D2E6), 0);
    lv_label_set_text(bottom_pill_label_, "Small Device  Big Possibilities");
    lv_obj_center(bottom_pill_label_);

    bottom_indicator_ = lv_obj_create(screen_);
    lv_obj_set_size(bottom_indicator_, 68, 2);
    lv_obj_set_pos(bottom_indicator_, (DISPLAY_WIDTH - 68) / 2, 468);
    lv_obj_set_style_radius(bottom_indicator_, 1, 0);
    lv_obj_set_style_bg_color(bottom_indicator_, lv_color_hex(0x4E607A), 0);
    lv_obj_set_style_bg_opa(bottom_indicator_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bottom_indicator_, 0, 0);
}

/**
 * @brief Apply visual selection state to the app grid buttons.
 */
void Desktop::UpdateAppSelectionVisuals() {
    for (uint8_t i = 0; i < DESKTOP_APP_COUNT; ++i) {
        if (app_btn_[i] == nullptr) {
            continue;
        }
        if (static_cast<int>(i) == selected_app_index_) {
            lv_obj_set_style_border_width(app_btn_[i], 2, 0);
            lv_obj_set_style_border_color(app_btn_[i], lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_opa(app_btn_[i], LV_OPA_COVER, 0);
            lv_obj_set_style_text_color(app_title_label_[i], lv_color_hex(0xFFE055), 0);
        } else {
            lv_obj_set_style_border_width(app_btn_[i], 1, 0);
            lv_obj_set_style_border_color(app_btn_[i], lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_opa(app_btn_[i], LV_OPA_30, 0);
            lv_obj_set_style_text_color(app_title_label_[i], lv_color_hex(0xE8F0FC), 0);
        }
    }
}

/**
 * @brief Poll board UP/DOWN buttons via GPBA02B and update clock/status periodically.
 */
void Desktop::HandlePeriodicTick() {
    Gpba02b* extender = Bsp::GetInstance().GetExtender();
    if (extender != nullptr) {
        uint8_t btn_up = 1;
        uint8_t btn_dn = 1;
        if (extender->ReadPin(kGpba02bPinBtnUp, &btn_up) == ESP_OK &&
            extender->ReadPin(kGpba02bPinBtnDn, &btn_dn) == ESP_OK) {
            if (last_btn_up_ == 1 && btn_up == 0) {
                int next = (selected_app_index_ <= 0) ? (DESKTOP_APP_COUNT - 1)
                                                      : (selected_app_index_ - 1);
                SelectApp(next);
            } else if (last_btn_dn_ == 1 && btn_dn == 0) {
                int next = (selected_app_index_ < 0 ||
                            selected_app_index_ >= static_cast<int>(DESKTOP_APP_COUNT) - 1)
                               ? 0
                               : (selected_app_index_ + 1);
                SelectApp(next);
            }
            last_btn_up_ = btn_up;
            last_btn_dn_ = btn_dn;
        }
    }

    tick_acc_ms_ += DESKTOP_TIMER_PERIOD_MS;
    if (tick_acc_ms_ >= 1000) {
        tick_acc_ms_ = 0;

        time_t now = 0;
        struct tm timeinfo = {};
        time(&now);
        localtime_r(&now, &timeinfo);
        if (timeinfo.tm_year >= (2025 - 1900)) {
            char time_buf[16];
            char date_buf[32];
            snprintf(time_buf, sizeof(time_buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
            strftime(date_buf, sizeof(date_buf), "%a, %b %d, %Y", &timeinfo);
            lv_label_set_text(clock_label_, time_buf);
            lv_label_set_text(date_label_, date_buf);
        }
    }
}

/**
 * @brief Register a callback invoked when an app icon is selected/activated.
 */
void Desktop::SetAppActivateCallback(DesktopAppActivateCallback cb, void* user_ctx) {
    app_cb_ = cb;
    app_cb_ctx_ = user_ctx;
}

/**
 * @brief Decode the selected app's PNG from the assets partition and update the card UI.
 */
void Desktop::UpdateFeatureCardForApp(int app_index) {
    int idx = (app_index >= 0 && app_index < static_cast<int>(DESKTOP_APP_COUNT))
                  ? app_index
                  : static_cast<int>(kDesktopAppCamera);
    const DesktopAppItem& item = kDesktopApps[idx];

    if (camera_icon_label_ != nullptr) {
        lv_label_set_text(camera_icon_label_, item.icon_utf8);
    }
    if (camera_title_label_ != nullptr) {
        lv_label_set_text(camera_title_label_, item.card_title);
    }
    if (camera_live_dot_ != nullptr) {
        lv_obj_set_style_bg_color(camera_live_dot_, lv_color_hex(item.card_status_dot_hex), 0);
        size_t status_len = strlen(item.card_status_text);
        int32_t dot_x = 186 - static_cast<int32_t>(status_len) * 7;
        if (dot_x < 118) {
            dot_x = 118;
        }
        lv_obj_set_pos(camera_live_dot_, dot_x, 10);
    }
    if (camera_live_label_ != nullptr) {
        lv_label_set_text(camera_live_label_, item.card_status_text);
    }
    if (camera_hint_label_ != nullptr) {
        lv_label_set_text(camera_hint_label_, item.card_description);
    }

    if (camera_preview_img_ != nullptr && item.card_png_asset != nullptr) {
        if (PngDecoder::GetInstance().DecodeAssetToRgb565(item.card_png_asset, &card_image_buf_) ==
            ESP_OK) {
            lv_image_set_src(camera_preview_img_, &card_image_buf_.lv_dsc);
            lv_obj_invalidate(camera_preview_img_);
        }
    }
}

/**
 * @brief Select a specific app icon in the 2x4 grid (-1 to clear selection).
 */
void Desktop::SelectApp(int app_index) {
    if (app_index < -1 || app_index >= static_cast<int>(DESKTOP_APP_COUNT)) {
        return;
    }
    selected_app_index_ = app_index;
    UpdateAppSelectionVisuals();
    UpdateFeatureCardForApp(selected_app_index_);

    if (selected_app_index_ >= 0 && bottom_pill_label_ != nullptr) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s: %s", kDesktopApps[selected_app_index_].title,
                 kDesktopApps[selected_app_index_].card_description);
        lv_label_set_text(bottom_pill_label_, buf);
    }

    if (selected_app_index_ >= 0 && app_cb_ != nullptr) {
        app_cb_(kDesktopApps[selected_app_index_].id, app_cb_ctx_);
    }
}

/**
 * @brief Update the clock and date strings displayed on the desktop header.
 */
void Desktop::SetClockAndDate(const char* time_str, const char* date_str) {
    if (!initialized_) {
        return;
    }
    lvgl_port_lock(0);
    if (time_str != nullptr && clock_label_ != nullptr) {
        lv_label_set_text(clock_label_, time_str);
    }
    if (date_str != nullptr && date_label_ != nullptr) {
        lv_label_set_text(date_label_, date_str);
    }
    lvgl_port_unlock();
}

/**
 * @brief Update the battery percentage and Wi-Fi connection state in the top status bar.
 */
void Desktop::SetSystemStatus(uint8_t battery_percent, bool wifi_connected, bool bt_connected) {
    if (!initialized_) {
        return;
    }
    if (battery_percent > 100) {
        battery_percent = 100;
    }

    lvgl_port_lock(0);
    if (bat_percent_label_ != nullptr) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%u%%", static_cast<unsigned>(battery_percent));
        lv_label_set_text(bat_percent_label_, buf);
    }
    if (wifi_icon_label_ != nullptr) {
        lv_label_set_text(wifi_icon_label_,
                          wifi_connected ? MATERIAL_SYMBOLS_WIFI : MATERIAL_SYMBOLS_WIFI_OFF);
    }
    if (bt_icon_label_ != nullptr) {
        lv_obj_set_style_text_opa(bt_icon_label_, bt_connected ? LV_OPA_COVER : LV_OPA_40, 0);
    }
    lvgl_port_unlock();
}

/**
 * @brief Update the Weather card values (temperature, city name, min/max range).
 */
void Desktop::SetWeatherInfo(int temp_c, const char* city, int min_c, int max_c) {
    if (!initialized_) {
        return;
    }
    lvgl_port_lock(0);
    if (weather_temp_label_ != nullptr) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d°C", temp_c);
        lv_label_set_text(weather_temp_label_, buf);
    }
    if (city != nullptr && weather_city_label_ != nullptr) {
        lv_label_set_text(weather_city_label_, city);
    }
    if (weather_range_label_ != nullptr) {
        char buf[24];
        snprintf(buf, sizeof(buf), "%d° - %d°", min_c, max_c);
        lv_label_set_text(weather_range_label_, buf);
    }
    lvgl_port_unlock();
}

/**
 * @brief Update the Printer card status values.
 */
void Desktop::SetPrinterInfo(bool ready, bool paper_ok, int temp_c) {
    if (!initialized_) {
        return;
    }
    lvgl_port_lock(0);
    if (printer_status_dot_ != nullptr) {
        lv_obj_set_style_bg_color(printer_status_dot_, lv_color_hex(ready ? 0x2ECC71 : 0xE74C3C),
                                  0);
    }
    if (printer_status_label_ != nullptr) {
        lv_label_set_text(printer_status_label_, ready ? "Ready" : "Busy");
    }
    if (printer_paper_label_ != nullptr) {
        lv_label_set_text(printer_paper_label_, paper_ok ? "Paper: OK" : "Paper: Out");
    }
    if (printer_temp_label_ != nullptr) {
        char buf[24];
        snprintf(buf, sizeof(buf), "Temp: %d°C", temp_c);
        lv_label_set_text(printer_temp_label_, buf);
    }
    lvgl_port_unlock();
}

/**
 * @brief Update the Camera card preview image descriptor.
 */
void Desktop::SetCameraPreviewImage(const lv_image_dsc_t* img_dsc) {
    if (!initialized_ || img_dsc == nullptr || camera_preview_img_ == nullptr) {
        return;
    }
    lvgl_port_lock(0);
    lv_image_set_src(camera_preview_img_, img_dsc);
    lvgl_port_unlock();
}

/**
 * @brief Update the text shown inside the bottom pill bar.
 */
void Desktop::SetBottomPillText(const char* text) {
    if (!initialized_ || text == nullptr || bottom_pill_label_ == nullptr) {
        return;
    }
    lvgl_port_lock(0);
    lv_label_set_text(bottom_pill_label_, text);
    lvgl_port_unlock();
}
