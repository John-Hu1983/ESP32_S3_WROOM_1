#include "device/lcd/st7796/st7796_lcd.h"
#include "config.h"

#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st7796.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "St7796Lcd"

// Custom init sequence matching AI_Profile's st7365p_panel_init:
// Keep ST7365P factory OTP registers intact and only set COLMOD (0x3A = 0x55).
static const st7796_lcd_init_cmd_t kSt7365pInitCmds[] = {
    {0x3A, (uint8_t[]){0x55}, 1, 0},
};

/**
 * @brief Construct the St7796Lcd device and attach to the shared SPI bus.
 */
St7796Lcd::St7796Lcd(Gpba02b* extender) {
    extender_ = extender;

    SpiLcdDeviceConfig io_cfg = {
        .host = DISPLAY_SPI_HOST,
        .cs_pin = DISPLAY_SPI_CS_PIN,
        .dc_pin = DISPLAY_DC_PIN,
        .clock_speed_hz = DISPLAY_SPI_CLK_HZ,
        .mode = DISPLAY_SPI_MODE,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(AttachPanelIo(io_cfg));

    InitializeLcdDisplay();
}

/**
 * @brief Perform hardware reset on the LCD panel via GPBA02B PA5 (LCD_RESET).
 */
void St7796Lcd::HardwareReset() {
    if (extender_ == nullptr) {
        ESP_LOGW(TAG, "Extender is null, skipping LCD hardware reset on PA5");
        return;
    }

    ESP_LOGI(TAG, "Hardware reset LCD via GPBA02B PA5");
    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinLcdReset, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinLcdReset, 1));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinLcdReset, 0));
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinLcdReset, 1));
    vTaskDelay(pdMS_TO_TICKS(120));
}

/**
 * @brief Initialize the ST7365P/ST7796 LCD driver and create the SpiLcdDisplay instance.
 */
void St7796Lcd::InitializeLcdDisplay() {
    ESP_LOGI(TAG, "Install ST7365P/ST7796 LCD driver");
    st7796_vendor_config_t vendor_config = {};
    vendor_config.init_cmds = kSt7365pInitCmds;
    vendor_config.init_cmds_size = sizeof(kSt7365pInitCmds) / sizeof(kSt7365pInitCmds[0]);

    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.reset_gpio_num = DISPLAY_RST_PIN;
    panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
    panel_config.bits_per_pixel = 16;
    panel_config.vendor_config = &vendor_config;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(panel_io_, &panel_config, &panel_));

    HardwareReset();
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_, DISPLAY_INVERT_COLOR));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_, DISPLAY_SWAP_XY));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_, true));

    ESP_LOGI(TAG, "Initialize LVGL library and port for standalone Desktop");
    lv_init();

    lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    port_cfg.task_priority = 4;
    port_cfg.task_stack = 8192;
#if CONFIG_SOC_CPU_CORES_NUM > 1
    port_cfg.task_affinity = 1;
#endif
    ESP_ERROR_CHECK(lvgl_port_init(&port_cfg));

    lvgl_port_display_cfg_t disp_cfg = {};
    disp_cfg.io_handle = panel_io_;
    disp_cfg.panel_handle = panel_;
    disp_cfg.control_handle = nullptr;
    disp_cfg.buffer_size = static_cast<uint32_t>(DISPLAY_WIDTH * 24);
    disp_cfg.double_buffer = true;
    disp_cfg.trans_size = 0;
    disp_cfg.hres = DISPLAY_WIDTH;
    disp_cfg.vres = DISPLAY_HEIGHT;
    disp_cfg.monochrome = false;
    disp_cfg.rotation.swap_xy = DISPLAY_SWAP_XY;
    disp_cfg.rotation.mirror_x = DISPLAY_MIRROR_X;
    disp_cfg.rotation.mirror_y = DISPLAY_MIRROR_Y;
    disp_cfg.color_format = LV_COLOR_FORMAT_RGB565;
    disp_cfg.flags.buff_dma = 1;
    disp_cfg.flags.buff_spiram = 0;
    disp_cfg.flags.sw_rotate = 0;
    disp_cfg.flags.swap_bytes = 1;
    disp_cfg.flags.full_refresh = 0;
    disp_cfg.flags.direct_mode = 0;

    lvgl_display_ = lvgl_port_add_disp(&disp_cfg);
    if (lvgl_display_ == nullptr) {
        ESP_LOGE(TAG, "Failed to register LVGL display");
        return;
    }

    if (DISPLAY_OFFSET_X != 0 || DISPLAY_OFFSET_Y != 0) {
        lv_display_set_offset(lvgl_display_, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y);
    }
}

/**
 * @brief Get the underlying LVGL display pointer.
 */
lv_display_t* St7796Lcd::GetLvglDisplay() const { return lvgl_display_; }
