#ifndef _GPBA02B_H_
#define _GPBA02B_H_

#include "bus/spi/spi_bus.h"

#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <stdbool.h>
#include <stdint.h>

// clang-format off

// GPBA02B SPI command bit definitions
#define GPBA02B_CMD_WRITE_BIT                   (0x80)
#define GPBA02B_CMD_READ_BIT                    (0x00)
#define GPBA02B_CMD_DEV1_BIT                    (0x40)
#define GPBA02B_CMD_ADDR_MASK                   (0x3F)
#define GPBA02B_CMD_SW_RESET                    (0xFF)

// GPBA02B Normal I/O registers (0x00 ~ 0x0E)
#define GPBA02B_REG_BUFA                        (0x00)
#define GPBA02B_REG_BUFB                        (0x01)
#define GPBA02B_REG_BUFC                        (0x02)
#define GPBA02B_REG_DIRA                        (0x04)
#define GPBA02B_REG_DIRB                        (0x05)
#define GPBA02B_REG_DIRC                        (0x06)
#define GPBA02B_REG_ATTA                        (0x08)
#define GPBA02B_REG_ATTB                        (0x09)
#define GPBA02B_REG_ATTC                        (0x0A)
#define GPBA02B_REG_DATA                        (0x0C)
#define GPBA02B_REG_DATB                        (0x0D)
#define GPBA02B_REG_DATC                        (0x0E)

// GPBA02B Accelerated bit-operation address offsets for BUF/DIR/ATT
#define GPBA02B_OP_WRITE_OFFSET                 (0x00)
#define GPBA02B_OP_AND_OFFSET                   (0x10)
#define GPBA02B_OP_OR_OFFSET                    (0x20)
#define GPBA02B_OP_XOR_OFFSET                   (0x30)

// GPBA02B New function unlock registers and keys
#define GPBA02B_REG_FUNC_EN0                    (0x03)
#define GPBA02B_REG_FUNC_EN1                    (0x07)
#define GPBA02B_FUNC_EN0_KEY                    (0x55)
#define GPBA02B_FUNC_EN1_KEY                    (0xAA)

// GPBA02B Interrupt, CMOS inverter, Current sink, and PWM control registers
#define GPBA02B_REG_INT_CTRL                    (0x0B)
#define GPBA02B_REG_CR_SWRST_CTRL               (0x13)
#define GPBA02B_REG_PA_PWM_EN                   (0x17)
#define GPBA02B_REG_PWMCK_CTRL                  (0x1B)
#define GPBA02B_REG_EDGE_CMOS_CTRL              (0x23)
#define GPBA02B_REG_PC_PWM_EN                   (0x27)

// GPBA02B PA0 ~ PA7 PWM duty registers
#define GPBA02B_REG_PA0_DUTY                    (0x1C)
#define GPBA02B_REG_PA1_DUTY                    (0x1D)
#define GPBA02B_REG_PA2_DUTY                    (0x1E)
#define GPBA02B_REG_PA3_DUTY                    (0x1F)
#define GPBA02B_REG_PA4_DUTY                    (0x2B)
#define GPBA02B_REG_PA5_DUTY                    (0x2C)
#define GPBA02B_REG_PA6_DUTY                    (0x2D)
#define GPBA02B_REG_PA7_DUTY                    (0x2E)

// GPBA02B PC0 ~ PC7 PWM duty registers
#define GPBA02B_REG_PC0_DUTY                    (0x2F)
#define GPBA02B_REG_PC1_DUTY                    (0x33)
#define GPBA02B_REG_PC2_DUTY                    (0x37)
#define GPBA02B_REG_PC3_DUTY                    (0x3B)
#define GPBA02B_REG_PC4_DUTY                    (0x3C)
#define GPBA02B_REG_PC5_DUTY                    (0x3D)
#define GPBA02B_REG_PC6_DUTY                    (0x3E)
#define GPBA02B_REG_PC7_DUTY                    (0x3F)

// GPBA02B Register 0x13 (CR_SWRST_CTRL) bit definitions
#define GPBA02B_SWRST_DISABLE_BIT               (1U << 7)
#define GPBA02B_PC_CR_EN_BIT                    (1U << 6)
#define GPBA02B_PC_CR_SEL_SHIFT                 (4U)
#define GPBA02B_PC_CR_SEL_MASK                  (0x30)
#define GPBA02B_PA_CR_EN_BIT                    (1U << 2)
#define GPBA02B_PA_CR_SEL_SHIFT                 (0U)
#define GPBA02B_PA_CR_SEL_MASK                  (0x03)

// GPBA02B Register 0x1B (PWMCK_CTRL) bit definitions
#define GPBA02B_PA_PWM_DIV_SHIFT                (4U)
#define GPBA02B_PA_PWM_DIV_MASK                 (0x70)
#define GPBA02B_PC_PWM_DIV_SHIFT                (0U)
#define GPBA02B_PC_PWM_DIV_MASK                 (0x07)

// GPBA02B Register 0x0B (INT_CTRL) and 0x23 (EDGE_CMOS_CTRL) bit definitions
#define GPBA02B_INT_FLAG_SHIFT                  (4U)
#define GPBA02B_INT_FLAG_MASK                   (0xF0)
#define GPBA02B_INT_EN_MASK                     (0x0F)
#define GPBA02B_INT_EDGE_SHIFT                  (4U)
#define GPBA02B_INT_EDGE_MASK                   (0xF0)
#define GPBA02B_CMOS_EN_MASK                    (0x0F)

// GPBA02B Hardware resource counts
#define GPBA02B_PORT_COUNT                      (3U)
#define GPBA02B_PINS_PER_PORT                   (8U)
#define GPBA02B_TOTAL_PIN_COUNT                 (24U)
#define GPBA02B_PWM_CHANNEL_COUNT               (16U)
#define GPBA02B_EDGE_SOURCE_COUNT               (4U)
#define GPBA02B_CMOS_CHANNEL_COUNT              (4U)
#define GPBA02B_CURRENT_SINK_STABILIZE_US       (200U)

// clang-format on

/**
 * @brief GPBA02B hardware DEVICE pin address selection.
 */
typedef enum {
    kGpba02bDevice0 = 0,  // DEVICE pin floating or tied low
    kGpba02bDevice1 = 1,  // DEVICE pin tied high
} Gpba02bDeviceId;

/**
 * @brief GPBA02B I/O port group identifier.
 */
typedef enum {
    kGpba02bPortA = 0,
    kGpba02bPortB = 1,
    kGpba02bPortC = 2,
} Gpba02bPort;

/**
 * @brief GPBA02B unified pin identifier across Port A, Port B, and Port C.
 *        Also includes schematic signal aliases for the JohnGao board (U002).
 */
typedef enum {
    // Port A (PA0 ~ PA7)
    kGpba02bPinPa0 = 0,
    kGpba02bPinPa1 = 1,
    kGpba02bPinPa2 = 2,
    kGpba02bPinPa3 = 3,
    kGpba02bPinPa4 = 4,
    kGpba02bPinPa5 = 5,
    kGpba02bPinPa6 = 6,
    kGpba02bPinPa7 = 7,

    // Port B (PB0 ~ PB7)
    kGpba02bPinPb0 = 8,
    kGpba02bPinPb1 = 9,
    kGpba02bPinPb2 = 10,
    kGpba02bPinPb3 = 11,
    kGpba02bPinPb4 = 12,
    kGpba02bPinPb5 = 13,
    kGpba02bPinPb6 = 14,
    kGpba02bPinPb7 = 15,

    // Port C (PC0 ~ PC7)
    kGpba02bPinPc0 = 16,
    kGpba02bPinPc1 = 17,
    kGpba02bPinPc2 = 18,
    kGpba02bPinPc3 = 19,
    kGpba02bPinPc4 = 20,
    kGpba02bPinPc5 = 21,
    kGpba02bPinPc6 = 22,
    kGpba02bPinPc7 = 23,

    // Schematic signal aliases on U002 (Modular_design.pdf)
    kGpba02bPinBtnUp = kGpba02bPinPa0,        // PA0/PWM0/INT0 -> BTN_UP
    kGpba02bPinBtnDn = kGpba02bPinPa1,        // PA1/PWM1/INT1 -> BTN_DN
    kGpba02bPinCamReset = kGpba02bPinPa2,     // PA2/PWM2/INT2 -> P0_CAM_RESET / INT_02
    kGpba02bPinCamPwdn = kGpba02bPinPa3,      // PA3/PWM3/INT3 -> P0_CAM_PWDN / INT_03
    kGpba02bPinCamLight = kGpba02bPinPa4,     // PA4/PWM4/INTF -> P0_CMA_LIGHT
    kGpba02bPinLcdReset = kGpba02bPinPa5,     // PA5/PWM5      -> LCD_RESET
    kGpba02bPinRc522Rst = kGpba02bPinPa6,     // PA6/PWM6      -> RC522_RST
    kGpba02bPinPwm07 = kGpba02bPinPa7,        // PA7/PWM7      -> PWM_07
    kGpba02bPinPdmEn = kGpba02bPinPb0,        // PB0/CMOS1_IN  -> PDM_EN
    kGpba02bPinI2sEn = kGpba02bPinPb1,        // PB1/CMOS1_OUT -> I2S_EN
    kGpba02bPinMetalEnable = kGpba02bPinPb2,  // PB2/CMOS2_IN  -> METAL_ENABLE
    kGpba02bPinPowerLock = kGpba02bPinPb3,    // PB3/CMOS2_OUT -> POWER_LOCK
    kGpba02bPinRc522Irq = kGpba02bPinPb4,     // PB4/CMOS3_IN  -> RC522_IRQ
    kGpba02bPinPwm08 = kGpba02bPinPc0,        // PC0/PWM8      -> PWM_08
    kGpba02bPinPwm09 = kGpba02bPinPc1,        // PC1/PWM9      -> PWM_09
    kGpba02bPinPwm10 = kGpba02bPinPc2,        // PC2/PWM10     -> PWM_010
    kGpba02bPinPwm11 = kGpba02bPinPc3,        // PC3/PWM11     -> PWM_011
    kGpba02bPinPwm12 = kGpba02bPinPc4,        // PC4/PWM12     -> PWM_012
    kGpba02bPinPwm13 = kGpba02bPinPc5,        // PC5/PWM13     -> PWM_013
    kGpba02bPinPwm14 = kGpba02bPinPc6,        // PC6/PWM14     -> PWM_014 (Motor IN_B)
    kGpba02bPinPwm15 = kGpba02bPinPc7,        // PC7/PWM15     -> PWM_015 (Motor IN_A)
} Gpba02bPin;

/**
 * @brief GPBA02B hardware accelerated bit-operation mode for BUF/DIR/ATT registers.
 */
typedef enum {
    kGpba02bBitOpWrite = GPBA02B_OP_WRITE_OFFSET,  // Direct register write (0x0x)
    kGpba02bBitOpAnd = GPBA02B_OP_AND_OFFSET,      // Hardware accelerated AND (0x1x)
    kGpba02bBitOpOr = GPBA02B_OP_OR_OFFSET,        // Hardware accelerated OR  (0x2x)
    kGpba02bBitOpXor = GPBA02B_OP_XOR_OFFSET,      // Hardware accelerated XOR (0x3x)
} Gpba02bBitOp;

/**
 * @brief GPBA02B GPIO cell configuration mode (per datasheet Section 5.4.2).
 */
typedef enum {
    kGpba02bGpioModeInputFloating = 0,       // ATT=0, DIR=0, BUF=0 (High-Z input, default)
    kGpba02bGpioModeInputPullDown,           // ATT=0, DIR=0, BUF=1 (100K pull-low input)
    kGpba02bGpioModeInputPullUp,             // ATT=1, DIR=0, BUF=1 (100K pull-high input)
    kGpba02bGpioModeOutputPushPull,          // ATT=0, DIR=1, BUF=0/1 (CMOS buffer output)
    kGpba02bGpioModeOutputPushPullInverted,  // ATT=1, DIR=1, BUF=0/1 (Inverted CMOS output)
    kGpba02bGpioModeOutputOpenDrainNmos,     // ATT=0, BUF=0, DIR=1(low) / DIR=0(floating)
    kGpba02bGpioModeOutputOpenDrainPmos,     // ATT=1, BUF=0, DIR=1(high) / DIR=0(floating)
    kGpba02bGpioModeWiredAnd,                // ATT=1, BUF=1, DIR=1(low) / DIR=0(pull-high)
    kGpba02bGpioModeWiredOr,                 // ATT=0, BUF=1, DIR=1(high) / DIR=0(pull-low)
} Gpba02bGpioMode;

/**
 * @brief GPBA02B 16-channel PWMIO identifier (PA[7:0] = PWM0~7, PC[7:0] = PWM8~15).
 */
typedef enum {
    kGpba02bPwm0 = 0,    // PA0
    kGpba02bPwm1 = 1,    // PA1
    kGpba02bPwm2 = 2,    // PA2
    kGpba02bPwm3 = 3,    // PA3
    kGpba02bPwm4 = 4,    // PA4
    kGpba02bPwm5 = 5,    // PA5
    kGpba02bPwm6 = 6,    // PA6
    kGpba02bPwm7 = 7,    // PA7
    kGpba02bPwm8 = 8,    // PC0
    kGpba02bPwm9 = 9,    // PC1
    kGpba02bPwm10 = 10,  // PC2
    kGpba02bPwm11 = 11,  // PC3
    kGpba02bPwm12 = 12,  // PC4
    kGpba02bPwm13 = 13,  // PC5
    kGpba02bPwm14 = 14,  // PC6
    kGpba02bPwm15 = 15,  // PC7
} Gpba02bPwmChannel;

/**
 * @brief GPBA02B PWMCK clock frequency divider selection (Section 5.5.2).
 */
typedef enum {
    kGpba02bPwmClkDiv1 = 0,    // 11 MHz
    kGpba02bPwmClkDiv2 = 1,    // 11 MHz / 2   (5.5 MHz)
    kGpba02bPwmClkDiv4 = 2,    // 11 MHz / 4   (2.75 MHz)
    kGpba02bPwmClkDiv16 = 3,   // 11 MHz / 16  (687.5 kHz)
    kGpba02bPwmClkDiv32 = 4,   // 11 MHz / 32  (343.75 kHz)
    kGpba02bPwmClkDiv64 = 5,   // 11 MHz / 64  (171.875 kHz)
    kGpba02bPwmClkDiv128 = 6,  // 11 MHz / 128 (85.9375 kHz)
    kGpba02bPwmClkDiv256 = 7,  // 11 MHz / 256 (42.96875 kHz)
} Gpba02bPwmClkDiv;

/**
 * @brief GPBA02B constant current sink level selection for PA/PC PWMIO (Section 5.6.1).
 */
typedef enum {
    kGpba02bCurrentSink29mA = 0,  // CR_SEL[1:0] = 00 (29 mA)
    kGpba02bCurrentSink22mA = 1,  // CR_SEL[1:0] = 01 (22 mA)
    kGpba02bCurrentSink15mA = 2,  // CR_SEL[1:0] = 10 (15 mA)
    kGpba02bCurrentSink7mA = 3,   // CR_SEL[1:0] = 11 (7 mA)
} Gpba02bCurrentSinkLevel;

/**
 * @brief GPBA02B external edge interrupt source on PA[3:0] (outputs flag on PA4/INTF).
 */
typedef enum {
    kGpba02bEdgeSourcePa0 = 0,  // INT0 on PA0 (BTN_UP)
    kGpba02bEdgeSourcePa1 = 1,  // INT1 on PA1 (BTN_DN)
    kGpba02bEdgeSourcePa2 = 2,  // INT2 on PA2 (INT_02 / P0_CAM_RESET)
    kGpba02bEdgeSourcePa3 = 3,  // INT3 on PA3 (INT_03 / P0_CAM_PWDN)
} Gpba02bEdgeSource;

/**
 * @brief GPBA02B edge interrupt trigger polarity (Section 5.7).
 */
typedef enum {
    kGpba02bEdgeRising = 0,   // Rising edge triggers interrupt (INT_EDGEx = 0)
    kGpba02bEdgeFalling = 1,  // Falling edge triggers interrupt (INT_EDGEx = 1)
} Gpba02bEdgeType;

/**
 * @brief GPBA02B built-in CMOS inverter channel shared with Port B (Section 5.8).
 */
typedef enum {
    kGpba02bCmos0 = 0,  // PB0 input -> PB1 inverted output
    kGpba02bCmos1 = 1,  // PB3 input -> PB2 inverted output
    kGpba02bCmos2 = 2,  // PB4 input -> PB5 inverted output
    kGpba02bCmos3 = 3,  // PB7 input -> PB6 inverted output
} Gpba02bCmosChannel;

typedef struct Gpba02b {
    SpiDevice spi;
    SemaphoreHandle_t register_bus_mutex;
    Gpba02bDeviceId device_id;
    bool func_unlocked;

    /* Shadow caches for write-only controls and configured GPIO modes. */
    uint8_t int_en_mask;
    uint8_t cr_swrst_ctrl;
    uint8_t pa_pwm_en;
    uint8_t pc_pwm_en;
    uint8_t pwm_clk_ctrl;
    uint8_t edge_cmos_ctrl;
    uint8_t pwm_duty[GPBA02B_PWM_CHANNEL_COUNT];
    Gpba02bGpioMode pin_mode[GPBA02B_PORT_COUNT][GPBA02B_PINS_PER_PORT];
} Gpba02b;

/*
 * Attach a zero-initialized extender to an initialized SPI bus and create its
 * transaction mutex. device_id must match the hardware DEVICE pin.
 */
esp_err_t gpba02b_init_device(Gpba02b* self, const SpiDeviceConfig* config, Gpba02bDeviceId device_id);

/* Detach SPI and release the mutex after all users have stopped. */
esp_err_t gpba02b_deinit_device(Gpba02b* self);

/*
 * Internal helpers in the implementation:
 * _gpba02b_build_command_byte encodes direction, DEVICE pin and register address.
 * _gpba02b_ensure_new_functions_unlocked enables extended registers on first use.
 * _gpba02b_get_port_buf_reg, _gpba02b_get_port_dir_reg, _gpba02b_get_port_att_reg
 * and _gpba02b_get_port_dat_reg map a port to its corresponding GPIO register.
 * _gpba02b_get_pwm_duty_reg maps a PWM channel to its duty register.
 * _gpba02b_decode_pin splits a unified pin identifier into a port and bit index.
 * _gpba02b_lock_register_bus serializes each register frame with the polling task.
 */

// =========================================================================
// Low-Level SPI Register & System Control APIs
// =========================================================================

/*
brief : Write one byte to a GPBA02B register.
argu in: reg_addr - 6-bit register address; data - byte to write.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_write_register(Gpba02b* self, uint8_t reg_addr, uint8_t data);

/*
brief : Read one byte from a GPBA02B register.
argu in: reg_addr - 6-bit register address.
argu out: data - register value. Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_read_register(Gpba02b* self, uint8_t reg_addr, uint8_t* data);

/*
brief : Apply a hardware write, AND, OR, or XOR to a GPIO register.
argu in: base_reg_addr - BUF, DIR, or ATT register address without the operation offset;
             bit_op - operation; data - byte operand.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_write_register_bit_op(Gpba02b* self, uint8_t base_reg_addr, Gpba02bBitOp bit_op, uint8_t data);

/*
brief : Send reset command 0xFF and clear the cached state on a successful transfer.
argu in: None.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_software_reset(Gpba02b* self);

/*
brief : Unlock PWM, current sink, interrupt, and inverter registers by writing
            0x55 to 0x03 and 0xAA to 0x07, then repeating both writes.
argu in: None.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_new_functions(Gpba02b* self);

/*
brief : Control whether the device accepts the 0xFF software reset command.
argu in: disabled - true to suppress software reset; false to allow it.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_software_reset_disabled(Gpba02b* self, bool disabled);

// =========================================================================
// GPIO Driver APIs
// =========================================================================

/*
brief : Configure the electrical mode of selected GPIO pins on one port.
argu in: port - target GPIO port; pin_mask - one bit per pin; mode - new GPIO mode.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_gpio_mode(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask, Gpba02bGpioMode mode);

/*
brief : Configure the electrical mode of one GPIO pin.
argu in: pin - unified pin identifier; mode - new GPIO mode.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_pin_mode(Gpba02b* self, Gpba02bPin pin, Gpba02bGpioMode mode);

/*
brief : Replace the entire GPIO port output buffer.
argu in: port - target GPIO port; value - 8-bit output buffer value.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_write_port(Gpba02b* self, Gpba02bPort port, uint8_t value);

/*
brief : Read the current levels on the physical pads of one GPIO port.
argu in: port - target GPIO port.
argu out: value - 8-bit pad state. Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_read_port(Gpba02b* self, Gpba02bPort port, uint8_t* value);

/*
brief : Read the output buffer without sampling the physical pads.
argu in: port - target GPIO port.
argu out: value - 8-bit output buffer value. Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_read_port_buffer(Gpba02b* self, Gpba02bPort port, uint8_t* value);

/*
brief : Set selected output buffer bits through the hardware OR operation.
argu in: port - target GPIO port; pin_mask - bits to set.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask);

/*
brief : Clear selected output buffer bits through the hardware AND operation.
argu in: port - target GPIO port; pin_mask - bits to clear.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_clear_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask);

/*
brief : Toggle selected output buffer bits through the hardware XOR operation.
argu in: port - target GPIO port; pin_mask - bits to toggle.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_toggle_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask);

/*
brief : Set the pin's logical output level according to its configured GPIO mode.
argu in: pin - unified pin identifier; level - desired logic level (0 or 1).
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_write_pin(Gpba02b* self, Gpba02bPin pin, uint8_t level);

/*
brief : Read the current level of one physical GPIO pad.
argu in: pin - unified pin identifier.
argu out: level - logic level (0 or 1). Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_read_pin(Gpba02b* self, Gpba02bPin pin, uint8_t* level);

/*
brief : Toggle one GPIO output.
argu in: pin - unified pin identifier.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_toggle_pin(Gpba02b* self, Gpba02bPin pin);

// =========================================================================
// PWM & Constant Current Sink Driver APIs
// =========================================================================

/*
brief : Set the PWM clock divider shared by the channels on one port.
argu in: port - GPIO port A or C; clk_div - PWM clock divider.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_pwm_clock_div(Gpba02b* self, Gpba02bPort port, Gpba02bPwmClkDiv clk_div);

/*
brief : Enable or disable one pin's PWM output.
argu in: channel - PWM channel 0-15; enable - true to enable PWM.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_pwm_channel(Gpba02b* self, Gpba02bPwmChannel channel, bool enable);

/*
brief : Enable or disable a group of PWM outputs on a single port.
argu in: port - GPIO port A or C; channel_mask - one bit per selected pin;
             enable - true to enable PWM.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_pwm_mask(Gpba02b* self, Gpba02bPort port, uint8_t channel_mask, bool enable);

/*
brief : Set a raw PWM duty value. On device 1, the PC7 write encodes as 0xFF,
            so the driver disables software reset before issuing it.
argu in: channel - PWM channel 0-15; duty - raw value from 0x00 to 0xFF.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_pwm_duty(Gpba02b* self, Gpba02bPwmChannel channel, uint8_t duty);

/*
brief : Convert a percentage to a raw PWM duty value and apply it.
argu in: channel - PWM channel 0-15; duty_percent - percentage, capped at 100.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_pwm_percent(Gpba02b* self, Gpba02bPwmChannel channel, uint8_t duty_percent);

/*
brief : Read the cached PWM duty setting without an SPI transaction.
argu in: channel - PWM channel 0-15.
argu out: Cached raw duty value; 0 if the channel is invalid.
*/
uint8_t gpba02b_get_pwm_duty(const Gpba02b* self, Gpba02bPwmChannel channel);

/*
brief : Update the PWM output polarity through the pin's attribute bit.
argu in: channel - PWM channel 0-15; inverted - true for inverted polarity.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_pwm_polarity_inverted(Gpba02b* self, Gpba02bPwmChannel channel, bool inverted);

/*
brief : Configure the current sink shared by a port's PWM outputs.
argu in: port - GPIO port A or C; enable - true to enable the sink;
             level - current sink level.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_configure_current_sink(Gpba02b* self, Gpba02bPort port, bool enable, Gpba02bCurrentSinkLevel level);

/*
brief : Unlock the controls, set the PWM clock and current sink, enable the selected
            PWM outputs, and wait 200 us for the current sink to stabilize.
argu in: port - GPIO port A or C; channel_mask - one bit per selected pin;
             level - current sink level; clk_div - PWM clock divider.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_configure_pwm_with_current_sink(Gpba02b* self, Gpba02bPort port, uint8_t channel_mask, Gpba02bCurrentSinkLevel level, Gpba02bPwmClkDiv clk_div);

// =========================================================================
// EDGE Interrupt Driver APIs (PA[3:0] inputs, PA4/INTF output)
// =========================================================================

/*
brief : Set the edge polarity and enable state of one interrupt source.
argu in: source - PA0-PA3 interrupt source; edge_type - rising or falling;
             enable - true to enable the interrupt.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_configure_edge_interrupt(Gpba02b* self, Gpba02bEdgeSource source, Gpba02bEdgeType edge_type, bool enable);

/*
brief : Change an interrupt's edge polarity without changing its enable state.
argu in: source - PA0-PA3 interrupt source; edge_type - rising or falling.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_set_edge_trigger_type(Gpba02b* self, Gpba02bEdgeSource source, Gpba02bEdgeType edge_type);

/*
brief : Enable or disable a single edge interrupt.
argu in: source - PA0-PA3 interrupt source; enable - true to enable the interrupt.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_edge_interrupt(Gpba02b* self, Gpba02bEdgeSource source, bool enable);

/*
brief : Enable or disable several edge interrupts in one operation.
argu in: source_mask - bits 0-3 select PA0-PA3; enable - true to enable those sources.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_edge_interrupt_mask(Gpba02b* self, uint8_t source_mask, bool enable);

/*
brief : Read the pending edge interrupt flags.
argu in: None.
argu out: flags - pending mask with bits 0-3 for PA0-PA3.
              Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_get_edge_interrupt_flags(Gpba02b* self, uint8_t* flags);

/*
brief : Check the pending flag for one edge interrupt source.
argu in: source - PA0-PA3 interrupt source.
argu out: triggered - true if the interrupt is pending.
              Returns ESP_OK or an error code.
*/
esp_err_t gpba02b_is_edge_interrupt_triggered(Gpba02b* self, Gpba02bEdgeSource source, bool* triggered);

/*
brief : Clear pending flags for the selected edge interrupts.
argu in: source_mask - bits 0-3 select PA0-PA3.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_clear_edge_interrupt_flags(Gpba02b* self, uint8_t source_mask);

/*
brief : Clear the pending flag for one edge interrupt.
argu in: source - PA0-PA3 interrupt source.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_clear_edge_interrupt_flag(Gpba02b* self, Gpba02bEdgeSource source);

// =========================================================================
// CMOS Inverter Driver APIs (Port B shared pins)
// =========================================================================

/*
brief : Enable or disable one CMOS inverter on Port B.
argu in: channel - inverter channel 0-3; enable - true to enable the inverter.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_cmos_inverter(Gpba02b* self, Gpba02bCmosChannel channel, bool enable);

/*
brief : Enable or disable multiple CMOS inverters in one operation.
argu in: channel_mask - bits 0-3 select the inverters; enable - true to enable them.
argu out: ESP_OK or an error code.
*/
esp_err_t gpba02b_enable_cmos_inverter_mask(Gpba02b* self, uint8_t channel_mask, bool enable);
#endif  // _GPBA02B_H_
