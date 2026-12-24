#define JOHNGAO_CAMERA_PHY_INTERNAL
#include "app/camera/camera_phy.h"

#include "bsp/bsp.h"
#include "config.h"
#include "sdkconfig.h"

#include <esp_check.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <img_converters.h>

#define TAG "CameraPhy"

#ifdef CONFIG_BOARD_TYPE_JOHNGAO_N8R2
#define CAPTURE_SIZE FRAMESIZE_QVGA
enum { CAPTURE_WIDTH = 320, CAPTURE_HEIGHT = 240 };
#else
#define CAPTURE_SIZE FRAMESIZE_VGA
enum { CAPTURE_WIDTH = 640, CAPTURE_HEIGHT = 480 };
#endif
enum { CROP_X = (CAPTURE_WIDTH - CAPTURE_HEIGHT) / 2 };
_Static_assert(CROP_X % 2 == 0 && CAPTURE_HEIGHT % 2 == 0, "YUV422 crop must use whole pixel pairs");

enum { CAMERA_CONTROL_MASK = (1U << kGpba02bPinCamReset) | (1U << kGpba02bPinCamPwdn) };
#if CONFIG_SCCB_HARDWARE_I2C_DRIVER_NEW
enum { REGISTER_TIMEOUT_MS = 20 };
#endif

static esp_err_t camera_open_controls(CameraPhy* phy) {
#if CONFIG_SCCB_HARDWARE_I2C_DRIVER_NEW
#if CONFIG_SCCB_HARDWARE_I2C_PORT1
    const int port = I2C_NUM_1;
#else
    const int port = I2C_NUM_0;
#endif
    i2c_master_bus_handle_t bus = NULL;
    ESP_RETURN_ON_ERROR(i2c_master_get_bus_handle(port, &bus), TAG, "Cannot get the camera I2C bus");
    const sensor_t* sensor = esp_camera_sensor_get();
    ESP_RETURN_ON_FALSE(sensor, ESP_ERR_INVALID_STATE, TAG, "Cannot read initial camera settings");
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BF20A6_SCCB_ADDR,
        .scl_speed_hz = CONFIG_SCCB_CLK_FREQ,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus, &device, &phy->controls), TAG, "Cannot add camera register access");
    phy->levels[CAMERA_SETTING_SHARPNESS] = (sensor->status.sharpness & 0x08) != 0;
    phy->levels[CAMERA_SETTING_MIRROR] = sensor->status.hmirror != 0;
    phy->levels[CAMERA_SETTING_FLIP] = sensor->status.vflip != 0;
    return ESP_OK;
#else
    (void)phy;
    return ESP_ERR_NOT_SUPPORTED;
#endif
}

static esp_err_t camera_write_register(CameraPhy* phy, uint8_t reg, uint8_t value, uint8_t mask) {
#if CONFIG_SCCB_HARDWARE_I2C_DRIVER_NEW
    if (mask != 0xff) {
        uint8_t current = 0;
        if (i2c_master_transmit_receive(phy->controls, &reg, 1, &current, 1, REGISTER_TIMEOUT_MS) != ESP_OK) {
            ESP_RETURN_ON_ERROR(i2c_master_transmit(phy->controls, &reg, 1, REGISTER_TIMEOUT_MS), TAG, "Cannot select BF20A6 register 0x%02x", reg);
            ESP_RETURN_ON_ERROR(i2c_master_receive(phy->controls, &current, 1, REGISTER_TIMEOUT_MS), TAG, "Cannot read BF20A6 register 0x%02x", reg);
        }
        value = (current & ~mask) | (value & mask);
    }
    const uint8_t data[] = {reg, value};
    ESP_RETURN_ON_ERROR(i2c_master_transmit(phy->controls, data, sizeof(data), REGISTER_TIMEOUT_MS), TAG, "Cannot write BF20A6 register 0x%02x", reg);
    return ESP_OK;
#else
    (void)phy;
    (void)reg;
    (void)value;
    (void)mask;
    return ESP_ERR_NOT_SUPPORTED;
#endif
}

static esp_err_t camera_write_setting(CameraPhy* phy, CameraSetting setting, int level) {
    switch (setting) {
        case CAMERA_SETTING_BRIGHTNESS:
            return camera_write_register(phy, 0x6f, level > 0 ? 0x40 | (level * 4) : -level * 4, 0x7f);
        case CAMERA_SETTING_CONTRAST:
            ESP_RETURN_ON_ERROR(camera_write_register(phy, 0xf1, 0, 0x40), TAG, "Cannot enable contrast adjustment");
            return camera_write_register(phy, 0xd6, 0x88 + level * 8, 0xff);
        case CAMERA_SETTING_SATURATION: {
            static const uint8_t defaults[] = {0xc8, 0xc0, 0xd0, 0xb0};
            for (uint8_t i = 0; i < sizeof(defaults); ++i) {
                ESP_RETURN_ON_ERROR(camera_write_register(phy, 0xb1 + i, defaults[i] + level * 8, 0xff), TAG, "Cannot adjust saturation");
            }
            return camera_write_register(phy, 0xf1, 0, 0x20);
        }
        case CAMERA_SETTING_EXPOSURE:
            ESP_RETURN_ON_ERROR(camera_write_register(phy, 0x24, 0x3c + level * 4, 0xff), TAG, "Cannot set the auto-exposure target");
            return camera_write_register(phy, 0x13, level == 0 ? 0 : 0x80, 0x80);
        case CAMERA_SETTING_GAIN:
            if (level == 0) {
                return camera_write_register(phy, 0x13, 0x04, 0x0c);
            }
            ESP_RETURN_ON_ERROR(camera_write_register(phy, 0x13, 0x08, 0x0c), TAG, "Cannot enable manual gain");
            return camera_write_register(phy, 0x87, 0x18 + (level - 1) * 8, 0x7f);
        case CAMERA_SETTING_WHITE_BALANCE:
            if (level == 0) {
                return camera_write_register(phy, 0xa0, 1, 1);
            }
            ESP_RETURN_ON_ERROR(camera_write_register(phy, 0xa0, 0, 1), TAG, "Cannot disable auto white balance");
            ESP_RETURN_ON_ERROR(camera_write_register(phy, 0x01, 0x1a - level * 3, 0x3f), TAG, "Cannot set blue gain");
            return camera_write_register(phy, 0x02, 0x15 + level * 3, 0x3f);
        case CAMERA_SETTING_SHARPNESS:
            return camera_write_register(phy, 0x70, level << 3, 0x08);
        case CAMERA_SETTING_MIRROR:
            return camera_write_register(phy, 0x4a, level << 3, 0x08);
        case CAMERA_SETTING_FLIP:
            return camera_write_register(phy, 0x4a, level << 2, 0x04);
        case CAMERA_SETTING_COLOR_BARS:
            return camera_write_register(phy, 0xb6, level, 0xff);
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

esp_err_t camera_open_sensor(CameraPhy* phy) {
#ifndef CONFIG_JOHNGAO_CAMERA_IO_VERIFIED
    ESP_LOGW(TAG, "Camera disabled: verify DOVDD, signal levels and shared GPIOs first");
    return ESP_ERR_NOT_SUPPORTED;
#endif

    ESP_RETURN_ON_FALSE(!phy->extender, ESP_ERR_INVALID_STATE, TAG, "Camera is already open");
    phy->extender = bsp_get_extender();
    ESP_RETURN_ON_FALSE(phy->extender, ESP_ERR_INVALID_STATE, TAG, "GPBA02B is not initialized");
    ESP_RETURN_ON_ERROR(gpba02b_write_pin(phy->extender, kGpba02bPinCamReset, 0), TAG, "Cannot assert camera reset");
    ESP_RETURN_ON_ERROR(gpba02b_write_pin(phy->extender, kGpba02bPinCamPwdn, 1), TAG, "Cannot assert camera standby");
    ESP_RETURN_ON_ERROR(gpba02b_set_gpio_mode(phy->extender, kGpba02bPortA, CAMERA_CONTROL_MASK, kGpba02bGpioModeOutputPushPull), TAG, "Cannot configure camera controls");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(gpba02b_write_pin(phy->extender, kGpba02bPinCamPwdn, 0), TAG, "Cannot wake the camera");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(gpba02b_write_pin(phy->extender, kGpba02bPinCamReset, 1), TAG, "Cannot release camera reset");
    vTaskDelay(pdMS_TO_TICKS(20));

    const camera_config_t config = {
        .pin_sccb_sda = CAMERA_SDA_PIN,
        .pin_sccb_scl = CAMERA_SCL_PIN,
        .pin_d0 = CAMERA_D0_PIN,
        .pin_d1 = CAMERA_D1_PIN,
        .pin_d2 = CAMERA_D2_PIN,
        .pin_d3 = CAMERA_D3_PIN,
        .pin_d4 = CAMERA_D4_PIN,
        .pin_d5 = CAMERA_D5_PIN,
        .pin_d6 = CAMERA_D6_PIN,
        .pin_d7 = CAMERA_D7_PIN,
        .pin_vsync = CAMERA_VSYNC_PIN,
        .pin_href = CAMERA_HREF_PIN,
        .pin_pclk = CAMERA_PCLK_PIN,
    };
    const esp_err_t err = bf20a6_open(&phy->sensor, &config, CAPTURE_SIZE);
    if (err != ESP_OK) {
        return err;
    }
    const esp_err_t controls_err = camera_open_controls(phy);
    if (controls_err != ESP_OK) {
        ESP_LOGW(TAG, "Camera preview available without adjustments: %s", esp_err_to_name(controls_err));
    }
    return ESP_OK;
}

void camera_close_sensor(CameraPhy* phy) {
#if CONFIG_SCCB_HARDWARE_I2C_DRIVER_NEW
    if (phy->controls) {
        const esp_err_t err = i2c_master_bus_rm_device(phy->controls);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Cannot remove camera control device: %s", esp_err_to_name(err));
        }
    }
#endif
    bf20a6_close(&phy->sensor);
    if (phy->extender) {
        const esp_err_t reset = gpba02b_write_pin(phy->extender, kGpba02bPinCamReset, 0);
        const esp_err_t pwdn = gpba02b_write_pin(phy->extender, kGpba02bPinCamPwdn, 1);
        if (reset != ESP_OK || pwdn != ESP_OK) {
            ESP_LOGE(TAG, "Cannot put camera in standby: RESET=%s PWDN=%s", esp_err_to_name(reset), esp_err_to_name(pwdn));
        }
    }
    *phy = (CameraPhy){0};
}

esp_err_t camera_adjust_setting(CameraPhy* phy, CameraSetting setting, int step, int* result) {
    if (!phy->controls) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    static const int minimum[] = {-5, -5, -5, -5, 0, -3, 0, 0, 0, 0};
    static const int maximum[] = {5, 5, 5, 5, 5, 3, 1, 1, 1, 1};
    _Static_assert(sizeof(minimum) / sizeof(*minimum) == CAMERA_SETTING_COUNT && sizeof(maximum) / sizeof(*maximum) == CAMERA_SETTING_COUNT, "Missing camera setting bounds");
    const unsigned index = (unsigned)setting;
    if (index >= CAMERA_SETTING_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }
    const int previous = phy->levels[index];
    int level = previous + (step > 0) - (step < 0);
    if (level < minimum[index]) {
        level = minimum[index];
    } else if (level > maximum[index]) {
        level = maximum[index];
    }
    if (level != previous) {
        const esp_err_t err = camera_write_setting(phy, setting, level);
        if (err != ESP_OK) {
            if (camera_write_setting(phy, setting, previous) != ESP_OK) {
                ESP_LOGE(TAG, "Could not restore camera setting %u; reopen the camera to reset it", index);
            }
            return err;
        }
        phy->levels[index] = level;
    }
    *result = level;
    return ESP_OK;
}

esp_err_t camera_read_preview(CameraPhy* phy, uint16_t* pixels) {
    ESP_RETURN_ON_FALSE(phy->sensor.initialized && pixels, ESP_ERR_INVALID_STATE, TAG, "Camera or preview buffer is not available");
    camera_fb_t* frame = esp_camera_fb_get();
    ESP_RETURN_ON_FALSE(frame, ESP_ERR_TIMEOUT, TAG, "No camera frame");

    esp_err_t ret = ESP_OK;
    uint8_t rgb[CAPTURE_HEIGHT * 3];
    ESP_GOTO_ON_FALSE(frame->buf && frame->format == PIXFORMAT_YUV422 && frame->width == CAPTURE_WIDTH && frame->height == CAPTURE_HEIGHT && frame->len >= CAPTURE_WIDTH * CAPTURE_HEIGHT * 2,
                      ESP_ERR_INVALID_SIZE, done, TAG, "Unexpected camera frame format or size");
    for (int y = 0; y < CAMERA_PREVIEW_SIZE; ++y) {
        const size_t row = y * CAPTURE_HEIGHT / CAMERA_PREVIEW_SIZE;
        const uint8_t* src = frame->buf + (row * CAPTURE_WIDTH + CROP_X) * 2;
        ESP_GOTO_ON_FALSE(fmt2rgb888_bounded(src, CAPTURE_HEIGHT * 2, frame->format, rgb, sizeof(rgb)), ESP_FAIL, done, TAG, "Cannot convert camera row");
        for (int x = 0; x < CAMERA_PREVIEW_SIZE; ++x) {
            const uint8_t* bgr = rgb + (x * CAPTURE_HEIGHT / CAMERA_PREVIEW_SIZE) * 3;
            *pixels++ = (uint16_t)(((bgr[2] & 0xf8) << 8) | ((bgr[1] & 0xfc) << 3) | (bgr[0] >> 3));
        }
    }

done:
    esp_camera_fb_return(frame);
    return ret;
}
