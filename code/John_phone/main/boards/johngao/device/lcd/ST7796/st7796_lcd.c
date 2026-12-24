#include "device/lcd/ST7796/st7796_lcd.h"
#include "config.h"

#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st7796.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "St7796Lcd"

static const st7796_lcd_init_cmd_t kSt7365pInitCmds[] = {
    {0x3A, (uint8_t[]){0x55}, 1, 0},
};

static void _st7796_reset_hardware(Gpba02b* extender) {
    if (extender == NULL) {
        ESP_LOGW(TAG, "Extender is null, skipping LCD hardware reset on PA5");
        return;
    }

    ESP_LOGI(TAG, "Hardware reset LCD via GPBA02B PA5");
    ESP_ERROR_CHECK(gpba02b_set_pin_mode(extender, kGpba02bPinLcdReset, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinLcdReset, 1));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinLcdReset, 0));
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinLcdReset, 1));
    vTaskDelay(pdMS_TO_TICKS(120));
}

static void _st7796_init_display(St7796Lcd* self, Gpba02b* extender) {
    ESP_LOGI(TAG, "Install ST7365P/ST7796 LCD driver");
    st7796_vendor_config_t vendor_config = {0};
    vendor_config.init_cmds = kSt7365pInitCmds;
    vendor_config.init_cmds_size = sizeof(kSt7365pInitCmds) / sizeof(kSt7365pInitCmds[0]);

    esp_lcd_panel_dev_config_t panel_config = {0};
    panel_config.reset_gpio_num = DISPLAY_RST_PIN;
    panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
    panel_config.bits_per_pixel = 16;
    panel_config.vendor_config = &vendor_config;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(self->spi.panel_io, &panel_config, &self->panel));

    _st7796_reset_hardware(extender);
    ESP_ERROR_CHECK(esp_lcd_panel_reset(self->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(self->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(self->panel, DISPLAY_INVERT_COLOR));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(self->panel, DISPLAY_SWAP_XY));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(self->panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(self->panel, true));

    ESP_LOGI(TAG, "Initialize LVGL library and port for standalone Desktop");
    lv_init();

    lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    port_cfg.task_priority = 4;
    port_cfg.task_stack = 8192;
#if CONFIG_SOC_CPU_CORES_NUM > 1
    port_cfg.task_affinity = 1;
#endif
    ESP_ERROR_CHECK(lvgl_port_init(&port_cfg));

    lvgl_port_display_cfg_t disp_cfg = {0};
    disp_cfg.io_handle = self->spi.panel_io;
    disp_cfg.panel_handle = self->panel;
    disp_cfg.buffer_size = DISPLAY_WIDTH * 24;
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

    self->display = lvgl_port_add_disp(&disp_cfg);
    if (self->display == NULL) {
        ESP_LOGE(TAG, "Failed to register LVGL display");
        ESP_ERROR_CHECK(ESP_FAIL);
        return;
    }

    if (DISPLAY_OFFSET_X != 0 || DISPLAY_OFFSET_Y != 0) {
        lv_display_set_offset(self->display, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y);
    }
}

void st7796_init_lcd(St7796Lcd* self, Gpba02b* extender) {
    const SpiLcdDeviceConfig io_cfg = {
        .host = DISPLAY_SPI_HOST,
        .cs_pin = DISPLAY_SPI_CS_PIN,
        .dc_pin = DISPLAY_DC_PIN,
        .clock_speed_hz = DISPLAY_SPI_CLK_HZ,
        .mode = DISPLAY_SPI_MODE,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(spi_attach_panel_io(&self->spi, &io_cfg));
    _st7796_init_display(self, extender);
}

lv_display_t* st7796_get_display(const St7796Lcd* self) {
    return self->display;
}
