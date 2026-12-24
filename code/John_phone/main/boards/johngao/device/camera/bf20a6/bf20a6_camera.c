#include "device/camera/bf20a6/bf20a6_camera.h"

#include <esp_check.h>
#include <sdkconfig.h>

#define TAG "Bf20a6Camera"

enum { BF20A6_XCLK_HZ = 24 * 1000 * 1000 };

esp_err_t bf20a6_open(Bf20a6Camera* camera, const camera_config_t* config, framesize_t frame_size) {
#if !CONFIG_BF20A6_SUPPORT
    ESP_LOGE(TAG, "BF20A6 sensor support is disabled");
    return ESP_ERR_NOT_SUPPORTED;
#endif

    ESP_RETURN_ON_FALSE(frame_size == FRAMESIZE_QVGA || frame_size == FRAMESIZE_VGA, ESP_ERR_INVALID_ARG, TAG, "Unsupported BF20A6 capture resolution: %d", (int)frame_size);
    ESP_RETURN_ON_FALSE(!camera->initialized && !esp_camera_sensor_get(), ESP_ERR_INVALID_STATE, TAG, "A camera is already initialized");

    camera_config_t settings = *config;
    settings.pin_pwdn = -1;
    settings.pin_reset = -1;
    settings.pin_xclk = -1;
    settings.xclk_freq_hz = BF20A6_XCLK_HZ;
    settings.pixel_format = PIXFORMAT_YUV422;
    settings.frame_size = frame_size;
    settings.fb_count = 1;
    settings.fb_location = CAMERA_FB_IN_PSRAM;
    settings.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
#if CONFIG_CAMERA_CONVERTER_ENABLED
    settings.conv_mode = CONV_DISABLE;
#endif

    ESP_RETURN_ON_ERROR(esp_camera_init(&settings), TAG, "Cannot initialize camera");
    camera->initialized = true;

    sensor_t* sensor = esp_camera_sensor_get();
    if (!sensor || sensor->id.PID != BF20A6_PID) {
        ESP_LOGE(TAG, "Detected camera is not a BF20A6");
        bf20a6_close(camera);
        return ESP_ERR_CAMERA_NOT_SUPPORTED;
    }
#if CONFIG_XIAOZHI_CAMERA_MIRROR_CONFIGURED
    int hmirror = 0;
    int vflip = 0;
#if CONFIG_XIAOZHI_CAMERA_HMIRROR
    hmirror = 1;
#endif
#if CONFIG_XIAOZHI_CAMERA_VFLIP
    vflip = 1;
#endif
    sensor->set_hmirror(sensor, hmirror);
    sensor->set_vflip(sensor, vflip);
#endif
    ESP_LOGI(TAG, "Camera initialized: format=%d", settings.pixel_format);
    return ESP_OK;
}

void bf20a6_close(Bf20a6Camera* camera) {
    if (camera->initialized) {
        const esp_err_t err = esp_camera_deinit();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Cannot deinitialize camera: %s", esp_err_to_name(err));
        }
        camera->initialized = false;
    }
}
