#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include "sdkconfig.h"

// clang-format off

// Audio configuration for JohnGao board
#define AUDIO_INPUT_SAMPLE_RATE                 16000
#define AUDIO_OUTPUT_SAMPLE_RATE                16000
#define PDM_CLK_IO                              (GPIO_NUM_41)
#define PDM_DATA_IO                             (GPIO_NUM_42)
#define PDM_CLK_FREQ                            (2 * 1000 * 1000)  // 2 MHz PDM clock frequency
#define PDM_DATA_FREQ                           (2 * 1000 * 1000)  // 2 MHz PDM data frequency
#define I2S_NUM                                 (I2S_NUM_0)
#define I2S_BCK_IO                              (GPIO_NUM_40)
#define I2S_WS_IO                               (GPIO_NUM_39)
#define I2S_DO_IO                               (GPIO_NUM_38)
#define I2S_DI_IO                               (GPIO_NUM_NC)

// LCD SPI2 bus configuration
#define SPI2_BUS_HOST                           (SPI2_HOST)
#if defined(CONFIG_BOARD_TYPE_JOHNGAO_N8R2)
#define SPI2_SCK_PIN                            (GPIO_NUM_36)
#define SPI2_MOSI_PIN                           (GPIO_NUM_35)
#define SPI2_MISO_PIN                           (GPIO_NUM_37)
#elif defined(CONFIG_BOARD_TYPE_JOHNGAO_N16R8)
// GPIO35-37 are reserved for octal PSRAM; the LCD does not connect MISO.
#define SPI2_SCK_PIN                            (GPIO_NUM_13)
#define SPI2_MOSI_PIN                           (GPIO_NUM_12)
#define SPI2_MISO_PIN                           (GPIO_NUM_NC)
#else
#error "Select a JohnGao hardware variant"
#endif
#define SPI2_MAX_TRANSFER_SZ                    (320 * 480 * sizeof(uint16_t))

// Shared SPI3 bus configuration (shared by GPBA02B and RC522)
#define SPI3_BUS_HOST                           (SPI3_HOST)
#define SPI3_SCK_PIN                            (GPIO_NUM_45)
#define SPI3_MOSI_PIN                           (GPIO_NUM_48)
#define SPI3_MISO_PIN                           (GPIO_NUM_47)
#define SPI3_MAX_TRANSFER_SZ                    (4096)

// LCD device configuration (ST7365P / ST7796 320x480 on SPI2)
#define DISPLAY_SPI_HOST                        (SPI2_BUS_HOST)
#define DISPLAY_SPI_CS_PIN                      (GPIO_NUM_21)
#define DISPLAY_DC_PIN                          (GPIO_NUM_14)
#define DISPLAY_RST_PIN                         (GPIO_NUM_NC)
#define DISPLAY_SPI_MODE                        0
#define DISPLAY_SPI_CLK_HZ                      (40 * 1000 * 1000)

#define DISPLAY_WIDTH                           320
#define DISPLAY_HEIGHT                          480
#define DISPLAY_MIRROR_X                        false
#define DISPLAY_MIRROR_Y                        true
#define DISPLAY_SWAP_XY                         false
#define DISPLAY_RGB_ORDER                       LCD_RGB_ELEMENT_ORDER_BGR
#define DISPLAY_INVERT_COLOR                    true
#define DISPLAY_OFFSET_X                        0
#define DISPLAY_OFFSET_Y                        0

// GPBA02B IO extender device configuration (U002 on SPI3)
#define EXTENDER_SPI_HOST                       (SPI3_BUS_HOST)
#define EXTENDER_SPI_CS_PIN                     (GPIO_NUM_46)
#define EXTENDER_SPI_MODE                       0
#define EXTENDER_SPI_CLK_HZ                     (8 * 1000 * 1000)  // 8 MHz SPI clock

// BF20A6 DVP connector on Modular_design.pdf, page 1.
#define CAMERA_SDA_PIN                          (GPIO_NUM_5)
#define CAMERA_SCL_PIN                          (GPIO_NUM_6)
#define CAMERA_D0_PIN                           (GPIO_NUM_8)
#define CAMERA_D1_PIN                           (GPIO_NUM_3)
#define CAMERA_D2_PIN                           (GPIO_NUM_20)
#define CAMERA_D3_PIN                           (GPIO_NUM_19)
#define CAMERA_D4_PIN                           (GPIO_NUM_18)
#define CAMERA_D5_PIN                           (GPIO_NUM_17)
#define CAMERA_D6_PIN                           (GPIO_NUM_16)
#define CAMERA_D7_PIN                           (GPIO_NUM_15)
#define CAMERA_VSYNC_PIN                        (GPIO_NUM_9)
#define CAMERA_HREF_PIN                         (GPIO_NUM_7)
#define CAMERA_PCLK_PIN                         (GPIO_NUM_10)

// clang-format on
#endif  // _BOARD_CONFIG_H_
