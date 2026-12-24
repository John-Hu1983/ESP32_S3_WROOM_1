#ifndef JOHNGAO_DESKTOP_H
#define JOHNGAO_DESKTOP_H

#include <esp_err.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef JOHNGAO_DESKTOP_INTERNAL
#include "app/camera/camera_runtime.h"
#include "png/png_decoder.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#endif

#define DESKTOP_APP_COUNT (8U)
#define DESKTOP_GRID_COLS (4U)
#define DESKTOP_GRID_ROWS (2U)
#define DESKTOP_TIMER_PERIOD_MS (50U)

/** Identifies the 8 desktop application icons in grid order. */
typedef enum {
    kDesktopAppCamera = 0,
    kDesktopAppAiAssistant = 1,
    kDesktopAppPrint = 2,
    kDesktopAppGallery = 3,
    kDesktopAppInspect = 4,
    kDesktopAppFilters = 5,
    kDesktopAppConnect = 6,
    kDesktopAppSettings = 7,
} DesktopAppId;

/** Called with the selected app and the caller's context. */
typedef void (*DesktopAppActivateCallback)(DesktopAppId app_id, void* user_ctx);

typedef struct Desktop Desktop;

#ifdef JOHNGAO_DESKTOP_INTERNAL

/** Appearance and feature-card content for one desktop tile. */
typedef struct {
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
} DesktopAppItem;

/** Owns the standalone LVGL home screen, camera app, and queued button gestures. */
struct Desktop {
    bool initialized;
    int selected_app_index;
    uint32_t tick_acc_ms;
    /** Copies button gestures from the signal task for consumption by the LVGL timer. */
    QueueHandle_t button_events;
    CameraApp camera_app;

    DesktopAppActivateCallback app_cb;
    void* app_cb_ctx;

    lv_obj_t* screen;
    lv_timer_t* ui_timer;

    // Top status bar
    lv_obj_t* title_label;
    lv_obj_t* wifi_icon_label;
    lv_obj_t* bt_icon_label;
    lv_obj_t* bat_percent_label;
    lv_obj_t* bat_icon_label;

    // Clock, date, and slogan
    lv_obj_t* clock_label;
    lv_obj_t* date_label;
    lv_obj_t* tagline_top_label;
    lv_obj_t* tagline_bottom_label;
    lv_obj_t* tagline_line;

    // Feature card and owned PNG pixel storage
    PngImageBuffer card_image_buf;
    lv_obj_t* camera_card;
    lv_obj_t* camera_preview_img;
    lv_obj_t* camera_icon_label;
    lv_obj_t* camera_title_label;
    lv_obj_t* camera_live_dot;
    lv_obj_t* camera_live_label;
    lv_obj_t* camera_hint_label;
    lv_obj_t* camera_capture_btn;

    // Weather card
    lv_obj_t* weather_card;
    lv_obj_t* weather_sun;
    lv_obj_t* weather_cloud_label;
    lv_obj_t* weather_temp_label;
    lv_obj_t* weather_city_label;
    lv_obj_t* weather_range_label;

    // Printer card
    lv_obj_t* printer_card;
    lv_obj_t* printer_title_label;
    lv_obj_t* printer_status_dot;
    lv_obj_t* printer_status_label;
    lv_obj_t* printer_paper_label;
    lv_obj_t* printer_temp_label;

    // App grid
    lv_obj_t* app_btn[DESKTOP_APP_COUNT];
    lv_obj_t* app_icon_label[DESKTOP_APP_COUNT];
    lv_obj_t* app_title_label[DESKTOP_APP_COUNT];

    // Bottom pill and home indicator
    lv_obj_t* bottom_pill;
    lv_obj_t* bottom_pill_label;
    lv_obj_t* bottom_indicator;
};

#endif

#ifdef __cplusplus
extern "C" {
#endif

/** Return the board-wide desktop, which lives for the lifetime of the board. */
Desktop* desktop_get_instance(void);

/**
 * Subscribe to button events, load the home screen, and start its LVGL timer.
 * The LCD, LVGL port, and signal bus must already be initialized.
 */
esp_err_t desktop_init_ui(Desktop* self);

/** Register an app-selection callback, or pass NULL to unregister it. */
void desktop_set_app_callback(Desktop* self, DesktopAppActivateCallback cb, void* user_ctx);

/** Select a tile (0–7), or clear the selection with -1. Call with LVGL access. */
void desktop_select_app(Desktop* self, int app_index);

/** Update the clock and date labels, leaving either label unchanged for NULL text. */
void desktop_set_clock_date(Desktop* self, const char* time_str, const char* date_str);

/** Update the battery percentage (capped at 100), Wi-Fi, and Bluetooth indicators. */
void desktop_set_system_status(Desktop* self, uint8_t battery_percent, bool wifi_connected, bool bt_connected);

/** Update temperatures in Celsius and the city, leaving the city unchanged for NULL. */
void desktop_set_weather_info(Desktop* self, int temp_c, const char* city, int min_c, int max_c);

/** Update printer readiness, paper status, and temperature in Celsius. */
void desktop_set_printer_info(Desktop* self, bool ready, bool paper_ok, int temp_c);

/** Display a borrowed image descriptor; it must remain valid while displayed. NULL is ignored. */
void desktop_set_camera_preview(Desktop* self, const lv_image_dsc_t* img_dsc);

/** Update the bottom pill label, leaving it unchanged for NULL text. */
void desktop_set_bottom_text(Desktop* self, const char* text);

#ifdef __cplusplus
}
#endif

#endif
