#ifndef _DESKTOP_H_
#define _DESKTOP_H_

#include "app/camera/camera_runtime.h"
#include "png/png_decoder.h"

#include <esp_err.h>
#include <esp_event_base.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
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

/*
brief : Notify the caller when a desktop app is selected.
argu in: app_id - selected app; user_ctx - caller context from registration.
argu out: None.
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
    uint32_t tick_acc_ms_ = 0;
    QueueHandle_t button_events_ = nullptr;
    CameraApp camera_app_;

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

    /*
    brief : Create the desktop singleton before building its widgets.
    argu in: None.
    argu out: None.
    */
    Desktop() = default;

    /*
    brief : Destroy the desktop singleton.
    argu in: None.
    argu out: None.
    */
    ~Desktop() = default;

    /*
    brief : Build the layered navy background and its decorative glow.
    argu in: None.
    argu out: None.
    */
    void BuildBackground();

    /*
    brief : Build the top status bar with the board title, Wi-Fi, Bluetooth, and battery.
    argu in: None.
    argu out: None.
    */
    void BuildTopStatusBar();

    /*
    brief : Build the header with the clock, date, and slogan.
    argu in: None.
    argu out: None.
    */
    void BuildClockAndHeader();

    /*
    brief : Build the camera preview card, its image widget, and the overlay controls.
    argu in: None.
    argu out: None.
    */
    void BuildCameraCard();

    /*
    brief : Build the weather card with its icon, temperature, city, and range.
    argu in: None.
    argu out: None.
    */
    void BuildWeatherCard();

    /*
    brief : Build the printer card with its status, paper, and temperature indicators.
    argu in: None.
    argu out: None.
    */
    void BuildPrinterCard();

    /*
    brief : Build the 2x4 grid of app buttons and labels.
    argu in: None.
    argu out: None.
    */
    void BuildAppGrid();

    /*
    brief : Build the bottom pill bar and home indicator.
    argu in: None.
    argu out: None.
    */
    void BuildBottomPill();

    /*
    brief : Highlight the selected app tile and reset the other tiles.
    argu in: None.
    argu out: None.
    */
    void UpdateAppSelectionVisuals();

    /*
    brief : Set the feature card text and load the selected app's PNG preview.
    argu in: app_index - app grid index; invalid indices fall back to Camera.
    argu out: None.
    */
    void UpdateFeatureCardForApp(int app_index);

    /*
    brief : Apply one pending button click on the LVGL task and refresh the clock and date.
    argu in: None.
    argu out: None.
    */
    void HandlePeriodicTick();

    /*
    brief : Hand an UP or DOWN button gesture from the signal task to the LVGL task.
    argu in: context - desktop instance; base and event_id - signal topic;
             data - button event payload, valid only during the callback.
    argu out: None.
    */
    static void _desktop_on_button_event(void* context, esp_event_base_t base, int32_t event_id,
                                         void* data);

    /*
    brief : Open the selected camera app when its card arrow is clicked.
    argu in: event - arrow click with the desktop as user data.
    argu out: None.
    */
    static void _desktop_open_camera(lv_event_t* event);

    /*
    brief : Dispatch an LVGL timer tick to the desktop that created it.
    argu in: timer - LVGL timer carrying the desktop pointer as user data.
    argu out: None.
    */
    static void LvglTimerCallback(lv_timer_t* timer);

    /*
    brief : Select the app tile clicked in the LVGL grid.
    argu in: event - click event carrying the tile index as user data.
    argu out: None.
    */
    static void LvglAppBtnClickCallback(lv_event_t* event);

public:
    /*
    brief : Prevent creation of a second desktop by copying the singleton.
    argu in: Source desktop.
    argu out: None; this constructor is deleted.
    */
    Desktop(const Desktop&) = delete;

    /*
    brief : Prevent replacement of the singleton by copy assignment.
    argu in: Source desktop.
    argu out: None; this operator is deleted.
    */
    Desktop& operator=(const Desktop&) = delete;

    /*
    brief : Access the board-wide desktop.
    argu in: None.
    argu out: Reference to the desktop singleton.
    */
    static Desktop& GetInstance();

    /*
    brief : Subscribe to button events, load the desktop, and start its LVGL timer.
    argu in: None.
    argu out: ESP_OK or an error code if the button subscription cannot be prepared.
    */
    esp_err_t Initialize();

    /*
    brief : Register a callback for app selection.
    argu in: cb - callback, or nullptr to unregister; user_ctx - context passed to cb.
    argu out: None.
    */
    void SetAppActivateCallback(DesktopAppActivateCallback cb, void* user_ctx);

    /*
    brief : Update the selected tile and feature card, and notify the registered callback.
    argu in: app_index - grid index from 0 to 7, or -1 to clear the selection.
    argu out: None.
    */
    void SelectApp(int app_index);

    /*
    brief : Update the clock and date labels in the desktop header.
    argu in: time_str, date_str - display text; nullptr leaves that label unchanged.
    argu out: None.
    */
    void SetClockAndDate(const char* time_str, const char* date_str);

    /*
    brief : Update the battery, Wi-Fi, and Bluetooth indicators.
    argu in: battery_percent - charge percentage, capped at 100;
             wifi_connected, bt_connected - current connection states.
    argu out: None.
    */
    void SetSystemStatus(uint8_t battery_percent, bool wifi_connected, bool bt_connected);

    /*
    brief : Update the weather card's temperature, location, and range.
    argu in: temp_c, min_c, max_c - current, minimum, and maximum temperatures in Celsius;
             city - city name, or nullptr to leave it unchanged.
    argu out: None.
    */
    void SetWeatherInfo(int temp_c, const char* city, int min_c, int max_c);

    /*
    brief : Update the status shown on the printer card.
    argu in: ready - printer readiness; paper_ok - whether paper remains;
             temp_c - printer temperature in Celsius.
    argu out: None.
    */
    void SetPrinterInfo(bool ready, bool paper_ok, int temp_c);

    /*
    brief : Point the camera card at a new LVGL preview image.
    argu in: img_dsc - borrowed image descriptor that must remain valid while displayed;
             nullptr leaves the preview unchanged.
    argu out: None.
    */
    void SetCameraPreviewImage(const lv_image_dsc_t* img_dsc);

    /*
    brief : Change the label in the bottom pill bar.
    argu in: text - replacement text, or nullptr to leave it unchanged.
    argu out: None.
    */
    void SetBottomPillText(const char* text);
};

#endif  // _DESKTOP_H_
