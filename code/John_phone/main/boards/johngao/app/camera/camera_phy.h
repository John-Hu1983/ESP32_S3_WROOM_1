#ifndef JOHNGAO_CAMERA_PHY_H_
#define JOHNGAO_CAMERA_PHY_H_

#include "app/camera/camera_types.h"
#include "device/camera/bf20a6/bf20a6_camera.h"
#include "device/extender/gpba02b.h"

#include <driver/i2c_master.h>
#include <esp_err.h>
#include <stdint.h>

typedef struct {
    Gpba02b* extender;
    Bf20a6Camera sensor;
    i2c_master_dev_handle_t controls;
    int levels[CAMERA_SETTING_COUNT];
} CameraPhy;

/*
 * Wake the BF20A6 and start DVP capture on the camera worker.
 * Pass a zero-initialized object after BSP initialization. Call camera_close_sensor
 * after any open attempt. When bring-up is disabled, no hardware is touched.
 */
esp_err_t camera_open_sensor(CameraPhy* phy);

/* Release register access and the capture driver before returning the sensor to standby. */
void camera_close_sensor(CameraPhy* phy);

/*
 * Apply a bounded step on the worker, or read the current value when step is zero.
 * On ESP_OK, write the confirmed value to result.
 */
esp_err_t camera_adjust_setting(CameraPhy* phy, CameraSetting setting, int step, int* result);

/*
 * Acquire a YUV422 frame, center-crop it, and scale it to RGB565.
 * Supply at least CAMERA_PREVIEW_SIZE squared pixels. The DVP frame is always returned.
 */
esp_err_t camera_read_preview(CameraPhy* phy, uint16_t* pixels);

#ifdef JOHNGAO_CAMERA_PHY_INTERNAL
/* Attach a register-access handle to the bus already owned by the capture driver. */
static esp_err_t camera_open_controls(CameraPhy* phy);

/* Write a BF20A6 register, preserving bits outside the mask. */
static esp_err_t camera_write_register(CameraPhy* phy, uint8_t reg, uint8_t value, uint8_t mask);

/* Translate a bounded UI level into BF20A6 register fields matching the driver's defaults. */
static esp_err_t camera_write_setting(CameraPhy* phy, CameraSetting setting, int level);
#endif

#endif
