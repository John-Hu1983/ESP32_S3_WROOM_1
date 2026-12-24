#include "device/camera/bf20a6/bf20a6_camera.h"

#include "esp32_camera.h"

#include <esp_log.h>
#include <new>

#define TAG "Bf20a6Camera"

constexpr int kBf20a6XclkHz = 24 * 1000 * 1000;

std::expected<std::unique_ptr<Camera>, esp_err_t> bf20a6_create_camera(camera_config_t config, framesize_t frame_size) {
#if !CONFIG_BF20A6_SUPPORT
    ESP_LOGE(TAG, "BF20A6 sensor support is disabled");
    return std::unexpected(ESP_ERR_NOT_SUPPORTED);
#endif

    if (frame_size != FRAMESIZE_QVGA && frame_size != FRAMESIZE_VGA) {
        ESP_LOGE(TAG, "Unsupported BF20A6 capture resolution: %d", static_cast<int>(frame_size));
        return std::unexpected(ESP_ERR_INVALID_ARG);
    }

    if (esp_camera_sensor_get() != nullptr) {
        ESP_LOGE(TAG, "A camera is already initialized");
        return std::unexpected(ESP_ERR_INVALID_STATE);
    }

    config.pin_pwdn = -1;
    config.pin_reset = -1;
    config.pin_xclk = -1;
    config.xclk_freq_hz = kBf20a6XclkHz;
    config.pixel_format = PIXFORMAT_YUV422;
    config.frame_size = frame_size;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
#if CONFIG_CAMERA_CONVERTER_ENABLED
    config.conv_mode = CONV_DISABLE;
#endif

    auto camera = std::unique_ptr<Esp32Camera>(new (std::nothrow) Esp32Camera(config));
    if (!camera) {
        ESP_LOGE(TAG, "Cannot allocate camera");
        return std::unexpected(ESP_ERR_NO_MEM);
    }
    if (const auto err = camera->GetInitStatus(); err != ESP_OK) {
        return std::unexpected(err);
    }

    const auto* sensor = esp_camera_sensor_get();
    if (sensor == nullptr || sensor->id.PID != BF20A6_PID) {
        ESP_LOGE(TAG, "Detected camera is not a BF20A6");
        return std::unexpected(ESP_ERR_CAMERA_NOT_SUPPORTED);
    }

    return camera;
}
