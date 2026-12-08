#ifndef _DESKTOP_H_
#define _DESKTOP_H_

#include "png/png_decoder.h"

#include <esp_err.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

// clang-format off
#define DESKTOP_APP_COUNT                       (8U)
#define DESKTOP_GRID_COLS                       (4U)
#define DESKTOP_GRID_ROWS                       (2U)
#define DESKTOP_TIMER_PERIOD_MS                 (50U)
// clang-format on

/**
 * @brief Identifier for the 8 desktop application icons in the 2x4 grid.
 */
enum DesktopAppId : uint8_t {
    kDesktopAppCamera = 0,
    kDesktopAppAiAssistant = 1,
    kDesktopAppPrint = 2,
    kDesktopAppGallery = 3,
    kDesktopAppInspect = 4,
    kDesktopAppFilters = 5,
    kDesktopAppConnect = 6,
    kDesktopAppSettings = 7,
};

/**
 * @brief Descriptor for one application tile in the 2x4 desktop grid and its feature card.
 */
struct DesktopAppItem {
    DesktopAppId id;
    const char* title;
    const char* icon_utf8;
    uint32_t grad_top_hex;
    uint32_t grad_bottom_hex;
    uint32_t icon_color_hex;
    const char* card_png_asset;
    const char* card_title;
    const char* card_status_text;
    uint32_t card_status_dot_hex;
    const char* card_description;
};

/**
 * @brief Callback signature invoked when a desktop app or card is activated.
 */
typedef void (*DesktopAppActivateCallback)(DesktopAppId app_id, void* user_ctx);

/**
 * @brief Standalone Desktop Control Center for the JohnGao 320x480 LCD.
 *        Owns the LVGL home screen and all interactive widgets independently of XiaoZhi UI.
 */
class Desktop {
private:
    bool initialized_ = false;
    int selected_app_index_ = -1;
    uint8_t last_btn_up_ = 1;
    uint8_t last_btn_dn_ = 1;
    uint32_t tick_acc_ms_ = 0;

    DesktopAppActivateCallback app_cb_ = nullptr;
    void* app_cb_ctx_ = nullptr;

    // Root screen and timer
    lv_obj_t* screen_ = nullptr;
    lv_timer_t* ui_timer_ = nullptr;

    // Top status bar widgets
    lv_obj_t* title_label_ = nullptr;
    lv_obj_t* wifi_icon_label_ = nullptr;
    lv_obj_t* bt_icon_label_ = nullptr;
    lv_obj_t* bat_percent_label_ = nullptr;
    lv_obj_t* bat_icon_label_ = nullptr;

    // Header clock, date, and slogan widgets
    lv_obj_t* clock_label_ = nullptr;
    lv_obj_t* date_label_ = nullptr;
    lv_obj_t* tagline_top_label_ = nullptr;
    lv_obj_t* tagline_bottom_label_ = nullptr;
    lv_obj_t* tagline_line_ = nullptr;

    // Camera / Feature live card widgets and decoded PNG buffer
    PngImageBuffer card_image_buf_ = {};
    lv_obj_t* camera_card_ = nullptr;
    lv_obj_t* camera_preview_img_ = nullptr;
    lv_obj_t* camera_icon_label_ = nullptr;
    lv_obj_t* camera_title_label_ = nullptr;
    lv_obj_t* camera_live_dot_ = nullptr;
    lv_obj_t* camera_live_label_ = nullptr;
    lv_obj_t* camera_hint_label_ = nullptr;
    lv_obj_t* camera_capture_btn_ = nullptr;

    // Weather card widgets
    lv_obj_t* weather_card_ = nullptr;
    lv_obj_t* weather_sun_ = nullptr;
    lv_obj_t* weather_cloud_label_ = nullptr;
    lv_obj_t* weather_temp_label_ = nullptr;
    lv_obj_t* weather_city_label_ = nullptr;
    lv_obj_t* weather_range_label_ = nullptr;

    // Printer card widgets
    lv_obj_t* printer_card_ = nullptr;
    lv_obj_t* printer_title_label_ = nullptr;
    lv_obj_t* printer_status_dot_ = nullptr;
    lv_obj_t* printer_status_label_ = nullptr;
    lv_obj_t* printer_paper_label_ = nullptr;
    lv_obj_t* printer_temp_label_ = nullptr;

    // 2x4 App grid widgets
    lv_obj_t* app_btn_[DESKTOP_APP_COUNT] = {nullptr};
    lv_obj_t* app_icon_label_[DESKTOP_APP_COUNT] = {nullptr};
    lv_obj_t* app_title_label_[DESKTOP_APP_COUNT] = {nullptr};

    // Bottom pill bar widgets
    lv_obj_t* bottom_pill_ = nullptr;
    lv_obj_t* bottom_pill_label_ = nullptr;
    lv_obj_t* bottom_indicator_ = nullptr;

    /**
     * @brief Private constructor to enforce singleton usage.
     */
    Desktop() = default;

    /**
     * @brief Destroy the Desktop instance.
     */
    ~Desktop() = default;

    /**
     * @brief Build the layered dark navy background and decorative glow arcs.
     */
    void BuildBackground();

    /**
     * @brief Build the top status bar (ESP32-S3, Wi-Fi, Bluetooth, Battery).
     */
    void BuildTopStatusBar();

    /**
     * @brief Build the large clock, date, and "Make Ideas Real" header area.
     */
    void BuildClockAndHeader();

    /**
     * @brief Build the Camera Live preview card and its interactive overlay controls.
     */
    void BuildCameraCard();

    /**
     * @brief Build the Weather card widget (icon, temperature, city, range).
     */
    void BuildWeatherCard();

    /**
     * @brief Build the Printer status card widget (status dot, paper, temperature).
     */
    void BuildPrinterCard();

    /**
     * @brief Build the 2x4 application icon button grid and labels.
     */
    void BuildAppGrid();

    /**
     * @brief Build the bottom rounded pill bar and home indicator line.
     */
    void BuildBottomPill();

    /**
     * @brief Apply visual selection state to the app grid buttons.
     */
    void UpdateAppSelectionVisuals();

    /**
     * @brief Decode the selected app's PNG from the assets partition and update the card UI.
     */
    void UpdateFeatureCardForApp(int app_index);

    /**
     * @brief Poll board UP/DOWN buttons via GPBA02B and update clock/status periodically.
     */
    void HandlePeriodicTick();

    /**
     * @brief Static LVGL timer callback forwarding to HandlePeriodicTick.
     */
    static void LvglTimerCallback(lv_timer_t* timer);

    /**
     * @brief Static LVGL button click callback for the 8 app grid tiles.
     */
    static void LvglAppBtnClickCallback(lv_event_t* event);

public:
    Desktop(const Desktop&) = delete;
    Desktop& operator=(const Desktop&) = delete;

    /**
     * @brief Return the global singleton Desktop instance.
     */
    static Desktop& GetInstance();

    /**
     * @brief Initialize and render the Desktop control center on the active LVGL display.
     */
    esp_err_t Initialize();

    /**
     * @brief Register a callback invoked when an app icon is selected/activated.
     */
    void SetAppActivateCallback(DesktopAppActivateCallback cb, void* user_ctx);

    /**
     * @brief Select a specific app icon in the 2x4 grid (-1 to clear selection).
     */
    void SelectApp(int app_index);

    /**
     * @brief Update the clock and date strings displayed on the desktop header.
     */
    void SetClockAndDate(const char* time_str, const char* date_str);

    /**
     * @brief Update the battery percentage and Wi-Fi connection state in the top status bar.
     */
    void SetSystemStatus(uint8_t battery_percent, bool wifi_connected, bool bt_connected);

    /**
     * @brief Update the Weather card values (temperature, city name, min/max range).
     */
    void SetWeatherInfo(int temp_c, const char* city, int min_c, int max_c);

    /**
     * @brief Update the Printer card status values.
     */
    void SetPrinterInfo(bool ready, bool paper_ok, int temp_c);

    /**
     * @brief Update the Camera card preview image descriptor.
     */
    void SetCameraPreviewImage(const lv_image_dsc_t* img_dsc);

    /**
     * @brief Update the text shown inside the bottom pill bar.
     */
    void SetBottomPillText(const char* text);
};

#endif  // _DESKTOP_H_
