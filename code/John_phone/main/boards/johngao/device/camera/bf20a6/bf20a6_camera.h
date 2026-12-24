#ifndef JOHNGAO_BF20A6_CAMERA_H_
#define JOHNGAO_BF20A6_CAMERA_H_

#include <esp_camera.h>
#include <stdbool.h>

typedef struct {
    bool initialized;
} Bf20a6Camera;

/*
 * Start capture with the module's external 24 MHz clock and YUV422 output.
 * The camera object must be zero-initialized, and the BSP must wake the module first.
 * Supply the board's DVP pins and SCCB pins or existing I2C port, and select QVGA or VGA.
 * Returns ESP_OK with ownership of the SDK camera, or an error without ownership.
 */
esp_err_t bf20a6_open(Bf20a6Camera* camera, const camera_config_t* config, framesize_t frame_size);

/* Deinitialize the SDK camera only if this object owns it. */
void bf20a6_close(Bf20a6Camera* camera);

#endif
