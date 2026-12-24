#ifndef JOHNGAO_BF20A6_CAMERA_H_
#define JOHNGAO_BF20A6_CAMERA_H_

#include "camera.h"

#include <esp_camera.h>
#include <expected>
#include <memory>

/*
brief : Open the BF20A6 camera using the module's external 24 MHz clock and YUV422.
argu in: config - board's DVP GPIOs and SCCB GPIOs or existing I2C port. The BSP must
         verify the I/O voltage and release RESET/PWDN before calling from a task.
         Call only when no other camera is initialized.
         frame_size - sensor resolution (QVGA or VGA).
argu out: Owned camera on success, or an ESP-IDF error on failure.
*/
std::expected<std::unique_ptr<Camera>, esp_err_t> bf20a6_create_camera(camera_config_t config, framesize_t frame_size = FRAMESIZE_VGA);

#endif
