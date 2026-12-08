#include "device/lcd/st7796/st7796_lcd.h"
#include "config.h"

#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st7796.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "St7796Lcd"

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
    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.reset_gpio_num = DISPLAY_RST_PIN;
    panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
    panel_config.bits_per_pixel = 16;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(panel_io_, &panel_config, &panel_));

    HardwareReset();
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_, DISPLAY_INVERT_COLOR));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel_, DISPLAY_SWAP_XY));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_, true));

    display_ =
        new SpiLcdDisplay(panel_io_, panel_, DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_OFFSET_X,
                          DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
}

/**
 * @brief Get the underlying LcdDisplay pointer.
 */
LcdDisplay* St7796Lcd::GetDisplay() const { return display_; }
