#ifndef JOHNGAO_CAMERA_PHY_H_
#define JOHNGAO_CAMERA_PHY_H_

#include "camera.h"

#include <esp_err.h>
#include <stdint.h>
#include <memory>

class Gpba02b;

inline constexpr int kCameraPreviewSize = 320;

class CameraPhy {
private:
    Gpba02b* extender_ = nullptr;
    std::unique_ptr<Camera> sensor_;

public:
    /*
    brief : Release the camera driver before returning the sensor to standby.
    argu in: None.
    argu out: None.
    */
    ~CameraPhy();

    /*
    brief : Wake the BF20A6 and start DVP capture on the camera worker.
    argu in: None; call once on a new instance after board initialization.
    argu out: ESP_OK or an error; no hardware is touched when bring-up is disabled.
    */
    esp_err_t camera_open_sensor();

    /*
    brief : Acquire a YUV422 frame and center-crop and scale it to RGB565.
    argu in: pixels - writable buffer of at least kCameraPreviewSize squared pixels.
    argu out: ESP_OK on completion, or an error; the DVP frame is always returned.
    */
    esp_err_t camera_read_preview(uint16_t* pixels);
};

#endif
