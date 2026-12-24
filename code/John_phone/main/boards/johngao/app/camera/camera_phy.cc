#include "app/camera/camera_phy.h"

#include "bsp/bsp.h"
#include "config.h"
#include "device/camera/bf20a6/bf20a6_camera.h"
#include "sdkconfig.h"

#include <esp_check.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "CameraPhy"

#ifdef CONFIG_BOARD_TYPE_JOHNGAO_N8R2
constexpr framesize_t kCaptureSize = FRAMESIZE_QVGA;
constexpr int kCaptureWidth = 320;
constexpr int kCaptureHeight = 240;
#else
constexpr framesize_t kCaptureSize = FRAMESIZE_VGA;
constexpr int kCaptureWidth = 640;
constexpr int kCaptureHeight = 480;
#endif
constexpr int kCropX = (kCaptureWidth - kCaptureHeight) / 2;
static_assert(kCropX % 2 == 0 && kCaptureHeight % 2 == 0);
constexpr uint8_t kCameraControlMask = (1U << kGpba02bPinCamReset) | (1U << kGpba02bPinCamPwdn);

CameraPhy::~CameraPhy() {
    sensor_.reset();
    if (extender_ != nullptr) {
        const auto reset = extender_->WritePin(kGpba02bPinCamReset, 0);
        const auto pwdn = extender_->WritePin(kGpba02bPinCamPwdn, 1);
        if (reset != ESP_OK || pwdn != ESP_OK) {
            ESP_LOGE(TAG, "Cannot put camera in standby: RESET=%s PWDN=%s", esp_err_to_name(reset), esp_err_to_name(pwdn));
        }
    }
}

esp_err_t CameraPhy::camera_open_sensor() {
#ifndef CONFIG_JOHNGAO_CAMERA_IO_VERIFIED
    ESP_LOGW(TAG, "Camera disabled: verify DOVDD, signal levels and shared GPIOs first");
    return ESP_ERR_NOT_SUPPORTED;
#endif

    ESP_RETURN_ON_FALSE(!extender_, ESP_ERR_INVALID_STATE, TAG, "Camera is already open");
    extender_ = Bsp::GetInstance().GetExtender();
    ESP_RETURN_ON_FALSE(extender_, ESP_ERR_INVALID_STATE, TAG, "GPBA02B is not initialized");
    ESP_RETURN_ON_ERROR(extender_->WritePin(kGpba02bPinCamReset, 0), TAG, "Cannot assert camera reset");
    ESP_RETURN_ON_ERROR(extender_->WritePin(kGpba02bPinCamPwdn, 1), TAG, "Cannot assert camera standby");
    ESP_RETURN_ON_ERROR(extender_->SetGpioMode(kGpba02bPortA, kCameraControlMask, kGpba02bGpioModeOutputPushPull),
                        TAG, "Cannot configure camera controls");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(extender_->WritePin(kGpba02bPinCamPwdn, 0), TAG, "Cannot wake the camera");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(extender_->WritePin(kGpba02bPinCamReset, 1), TAG, "Cannot release camera reset");
    vTaskDelay(pdMS_TO_TICKS(20));

    camera_config_t config = {};
    config.pin_sccb_sda = CAMERA_SDA_PIN;
    config.pin_sccb_scl = CAMERA_SCL_PIN;
    config.pin_d0 = CAMERA_D0_PIN;
    config.pin_d1 = CAMERA_D1_PIN;
    config.pin_d2 = CAMERA_D2_PIN;
    config.pin_d3 = CAMERA_D3_PIN;
    config.pin_d4 = CAMERA_D4_PIN;
    config.pin_d5 = CAMERA_D5_PIN;
    config.pin_d6 = CAMERA_D6_PIN;
    config.pin_d7 = CAMERA_D7_PIN;
    config.pin_vsync = CAMERA_VSYNC_PIN;
    config.pin_href = CAMERA_HREF_PIN;
    config.pin_pclk = CAMERA_PCLK_PIN;

    auto sensor = bf20a6_create_camera(config, kCaptureSize);
    if (!sensor) {
        return sensor.error();
    }
    sensor_ = std::move(*sensor);
    return ESP_OK;
}

esp_err_t CameraPhy::camera_read_preview(uint16_t* pixels) {
    ESP_RETURN_ON_FALSE(sensor_ && pixels, ESP_ERR_INVALID_STATE, TAG, "Camera or preview buffer is not available");
    const std::unique_ptr<camera_fb_t, decltype(&esp_camera_fb_return)> frame(esp_camera_fb_get(), esp_camera_fb_return);
    ESP_RETURN_ON_FALSE(frame, ESP_ERR_TIMEOUT, TAG, "No camera frame");
    ESP_RETURN_ON_FALSE(frame->buf && frame->format == PIXFORMAT_YUV422 && frame->width == kCaptureWidth && frame->height == kCaptureHeight && frame->len >= kCaptureWidth * kCaptureHeight * 2,
                        ESP_ERR_INVALID_SIZE, TAG, "Unexpected camera frame format or size");

    uint8_t rgb[kCaptureHeight * 3];
    for (int y = 0; y < kCameraPreviewSize; ++y) {
        const size_t row = y * kCaptureHeight / kCameraPreviewSize;
        const auto* src = frame->buf + (row * kCaptureWidth + kCropX) * 2;
        ESP_RETURN_ON_FALSE(fmt2rgb888_bounded(src, kCaptureHeight * 2, frame->format, rgb, sizeof(rgb)), ESP_FAIL, TAG, "Cannot convert camera row");
        for (int x = 0; x < kCameraPreviewSize; ++x) {
            const auto* bgr = rgb + (x * kCaptureHeight / kCameraPreviewSize) * 3;
            *pixels++ = static_cast<uint16_t>(((bgr[2] & 0xF8) << 8) | ((bgr[1] & 0xFC) << 3) | (bgr[0] >> 3));
        }
    }
    return ESP_OK;
}
