#include "device/extender/gpba02b.h"
#include "config.h"

#include <esp_check.h>
#include <esp_log.h>
#include <esp_rom_sys.h>
#include <string.h>

#define TAG "Gpba02b"

/**
 * @brief Construct the Gpba02b device driver using default board SPI configuration.
 */
Gpba02b::Gpba02b(Gpba02bDeviceId device_id) {
    device_id_ = device_id;

    SpiDeviceConfig spi_cfg = {
        .host = EXTENDER_SPI_HOST,
        .cs_pin = EXTENDER_SPI_CS_PIN,
        .clock_speed_hz = EXTENDER_SPI_CLK_HZ,
        .mode = EXTENDER_SPI_MODE,
        .cs_ena_pretrans = 0,
        .cs_ena_posttrans = 0,
        .queue_size = 4,
    };
    ESP_ERROR_CHECK(Attach(spi_cfg));
}

/**
 * @brief Construct the Gpba02b device driver with a custom SpiDeviceConfig.
 */
Gpba02b::Gpba02b(const SpiDeviceConfig& spi_cfg, Gpba02bDeviceId device_id) {
    device_id_ = device_id;
    ESP_ERROR_CHECK(Attach(spi_cfg));
}

/**
 * @brief Build the 8-bit SPI command byte from R/W flag, device ID, and 6-bit address.
 */
uint8_t Gpba02b::BuildCommandByte(bool is_write, uint8_t reg_addr) const {
    uint8_t cmd = reg_addr & GPBA02B_CMD_ADDR_MASK;
    if (is_write) {
        cmd |= GPBA02B_CMD_WRITE_BIT;
    }
    if (device_id_ == kGpba02bDevice1) {
        cmd |= GPBA02B_CMD_DEV1_BIT;
    }
    return cmd;
}

/**
 * @brief Ensure the GPBA02B new function registers (0x03/0x07) are unlocked.
 */
esp_err_t Gpba02b::EnsureNewFunctionsUnlocked() {
    if (func_unlocked_) {
        return ESP_OK;
    }
    return EnableNewFunctions();
}

/**
 * @brief Get the BUFx register address for the specified port.
 */
esp_err_t Gpba02b::GetPortBufReg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != nullptr, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
    switch (port) {
        case kGpba02bPortA:
            *reg_addr = GPBA02B_REG_BUFA;
            return ESP_OK;
        case kGpba02bPortB:
            *reg_addr = GPBA02B_REG_BUFB;
            return ESP_OK;
        case kGpba02bPortC:
            *reg_addr = GPBA02B_REG_BUFC;
            return ESP_OK;
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Get the DIRx register address for the specified port.
 */
esp_err_t Gpba02b::GetPortDirReg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != nullptr, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
    switch (port) {
        case kGpba02bPortA:
            *reg_addr = GPBA02B_REG_DIRA;
            return ESP_OK;
        case kGpba02bPortB:
            *reg_addr = GPBA02B_REG_DIRB;
            return ESP_OK;
        case kGpba02bPortC:
            *reg_addr = GPBA02B_REG_DIRC;
            return ESP_OK;
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Get the ATTx register address for the specified port.
 */
esp_err_t Gpba02b::GetPortAttReg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != nullptr, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
    switch (port) {
        case kGpba02bPortA:
            *reg_addr = GPBA02B_REG_ATTA;
            return ESP_OK;
        case kGpba02bPortB:
            *reg_addr = GPBA02B_REG_ATTB;
            return ESP_OK;
        case kGpba02bPortC:
            *reg_addr = GPBA02B_REG_ATTC;
            return ESP_OK;
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Get the DATx register address for the specified port.
 */
esp_err_t Gpba02b::GetPortDatReg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != nullptr, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
    switch (port) {
        case kGpba02bPortA:
            *reg_addr = GPBA02B_REG_DATA;
            return ESP_OK;
        case kGpba02bPortB:
            *reg_addr = GPBA02B_REG_DATB;
            return ESP_OK;
        case kGpba02bPortC:
            *reg_addr = GPBA02B_REG_DATC;
            return ESP_OK;
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Get the duty control register address for the specified PWM channel.
 */
esp_err_t Gpba02b::GetPwmDutyReg(Gpba02bPwmChannel channel, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != nullptr, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
    switch (channel) {
        case kGpba02bPwm0:
            *reg_addr = GPBA02B_REG_PA0_DUTY;
            return ESP_OK;
        case kGpba02bPwm1:
            *reg_addr = GPBA02B_REG_PA1_DUTY;
            return ESP_OK;
        case kGpba02bPwm2:
            *reg_addr = GPBA02B_REG_PA2_DUTY;
            return ESP_OK;
        case kGpba02bPwm3:
            *reg_addr = GPBA02B_REG_PA3_DUTY;
            return ESP_OK;
        case kGpba02bPwm4:
            *reg_addr = GPBA02B_REG_PA4_DUTY;
            return ESP_OK;
        case kGpba02bPwm5:
            *reg_addr = GPBA02B_REG_PA5_DUTY;
            return ESP_OK;
        case kGpba02bPwm6:
            *reg_addr = GPBA02B_REG_PA6_DUTY;
            return ESP_OK;
        case kGpba02bPwm7:
            *reg_addr = GPBA02B_REG_PA7_DUTY;
            return ESP_OK;
        case kGpba02bPwm8:
            *reg_addr = GPBA02B_REG_PC0_DUTY;
            return ESP_OK;
        case kGpba02bPwm9:
            *reg_addr = GPBA02B_REG_PC1_DUTY;
            return ESP_OK;
        case kGpba02bPwm10:
            *reg_addr = GPBA02B_REG_PC2_DUTY;
            return ESP_OK;
        case kGpba02bPwm11:
            *reg_addr = GPBA02B_REG_PC3_DUTY;
            return ESP_OK;
        case kGpba02bPwm12:
            *reg_addr = GPBA02B_REG_PC4_DUTY;
            return ESP_OK;
        case kGpba02bPwm13:
            *reg_addr = GPBA02B_REG_PC5_DUTY;
            return ESP_OK;
        case kGpba02bPwm14:
            *reg_addr = GPBA02B_REG_PC6_DUTY;
            return ESP_OK;
        case kGpba02bPwm15:
            *reg_addr = GPBA02B_REG_PC7_DUTY;
            return ESP_OK;
        default:
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Convert a unified Gpba02bPin into its port and bit index (0~7).
 */
esp_err_t Gpba02b::DecodePin(Gpba02bPin pin, Gpba02bPort* port, uint8_t* bit_index) {
    ESP_RETURN_ON_FALSE(port != nullptr && bit_index != nullptr, ESP_ERR_INVALID_ARG, TAG,
                        "Null output pointer");
    uint8_t raw_pin = static_cast<uint8_t>(pin);
    ESP_RETURN_ON_FALSE(raw_pin < GPBA02B_TOTAL_PIN_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid pin %u", raw_pin);

    *port = static_cast<Gpba02bPort>(raw_pin / GPBA02B_PINS_PER_PORT);
    *bit_index = raw_pin % GPBA02B_PINS_PER_PORT;
    return ESP_OK;
}

/**
 * @brief Write an 8-bit value to a 6-bit GPBA02B register address.
 */
esp_err_t Gpba02b::WriteRegister(uint8_t reg_addr, uint8_t data) {
    ESP_RETURN_ON_FALSE(reg_addr <= GPBA02B_CMD_ADDR_MASK, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid register address 0x%02X", reg_addr);
    return WriteFrame16(BuildCommandByte(true, reg_addr), data);
}

/**
 * @brief Read an 8-bit value from a 6-bit GPBA02B register address.
 */
esp_err_t Gpba02b::ReadRegister(uint8_t reg_addr, uint8_t* data) {
    ESP_RETURN_ON_FALSE(data != nullptr, ESP_ERR_INVALID_ARG, TAG, "data pointer is null");
    ESP_RETURN_ON_FALSE(reg_addr <= GPBA02B_CMD_ADDR_MASK, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid register address 0x%02X", reg_addr);
    return TransferFrame16(BuildCommandByte(false, reg_addr), 0x00, nullptr, data);
}

/**
 * @brief Execute a hardware-accelerated bitwise operation (Write/AND/OR/XOR)
 *        on a base I/O register (BUFA/B/C, DIRA/B/C, or ATTA/B/C).
 */
esp_err_t Gpba02b::WriteRegisterBitOp(uint8_t base_reg_addr, Gpba02bBitOp bit_op, uint8_t data) {
    ESP_RETURN_ON_FALSE(base_reg_addr <= GPBA02B_REG_ATTC, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid base I/O register 0x%02X", base_reg_addr);

    uint8_t target_reg = (base_reg_addr & 0x0F) | static_cast<uint8_t>(bit_op);
    return WriteRegister(target_reg, data);
}

/**
 * @brief Send the 0xFF software reset command to reset all GPBA02B registers to default.
 */
esp_err_t Gpba02b::SoftwareReset() {
    esp_err_t err = WriteFrame16(GPBA02B_CMD_SW_RESET, 0x00);
    if (err == ESP_OK) {
        func_unlocked_ = false;
        int_en_mask_ = 0x00;
        cr_swrst_ctrl_ = 0x00;
        pa_pwm_en_ = 0x00;
        pc_pwm_en_ = 0x00;
        pwm_clk_ctrl_ = 0x00;
        edge_cmos_ctrl_ = 0x00;
        memset(pwm_duty_, 0, sizeof(pwm_duty_));
        memset(pin_mode_, 0, sizeof(pin_mode_));
    }
    return err;
}

/**
 * @brief Execute the mandatory unlock sequence (0x03=0x55, 0x07=0xAA twice)
 *        to enable PWMIO, Constant Current Sink, Edge Interrupt, and CMOS registers.
 */
esp_err_t Gpba02b::EnableNewFunctions() {
    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_FUNC_EN0, GPBA02B_FUNC_EN0_KEY), TAG,
                        "Failed unlock step 1 (0x03=0x55)");
    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_FUNC_EN1, GPBA02B_FUNC_EN1_KEY), TAG,
                        "Failed unlock step 2 (0x07=0xAA)");
    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_FUNC_EN0, GPBA02B_FUNC_EN0_KEY), TAG,
                        "Failed unlock step 3 (0x03=0x55)");
    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_FUNC_EN1, GPBA02B_FUNC_EN1_KEY), TAG,
                        "Failed unlock step 4 (0x07=0xAA)");

    func_unlocked_ = true;
    return ESP_OK;
}

/**
 * @brief Enable or disable the 0xFF software reset command (Register 0x13 Bit 7).
 *        Must be disabled before writing PC7 PWM duty when Device ID is 1.
 */
esp_err_t Gpba02b::SetSoftwareResetDisabled(bool disabled) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t next_val = cr_swrst_ctrl_;
    if (disabled) {
        next_val |= GPBA02B_SWRST_DISABLE_BIT;
    } else {
        next_val &= static_cast<uint8_t>(~GPBA02B_SWRST_DISABLE_BIT);
    }

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_CR_SWRST_CTRL, next_val), TAG,
                        "Failed to update software reset control");
    cr_swrst_ctrl_ = next_val;
    return ESP_OK;
}

/**
 * @brief Configure the GPIO mode for one or more pins on a port using a bitmask.
 */
esp_err_t Gpba02b::SetGpioMode(Gpba02bPort port, uint8_t pin_mask, Gpba02bGpioMode mode) {
    if (pin_mask == 0) {
        return ESP_OK;
    }

    uint8_t buf_reg = 0;
    uint8_t dir_reg = 0;
    uint8_t att_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port for BUF");
    ESP_RETURN_ON_ERROR(GetPortDirReg(port, &dir_reg), TAG, "Invalid port for DIR");
    ESP_RETURN_ON_ERROR(GetPortAttReg(port, &att_reg), TAG, "Invalid port for ATT");

    uint8_t buf_val = 0;
    uint8_t dir_val = 0;
    uint8_t att_val = 0;
    ESP_RETURN_ON_ERROR(ReadRegister(buf_reg, &buf_val), TAG, "Failed to read BUF register");
    ESP_RETURN_ON_ERROR(ReadRegister(dir_reg, &dir_val), TAG, "Failed to read DIR register");
    ESP_RETURN_ON_ERROR(ReadRegister(att_reg, &att_val), TAG, "Failed to read ATT register");

    switch (mode) {
        case kGpba02bGpioModeInputFloating:
            buf_val &= static_cast<uint8_t>(~pin_mask);
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val &= static_cast<uint8_t>(~pin_mask);
            break;
        case kGpba02bGpioModeInputPullDown:
            buf_val |= pin_mask;
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val &= static_cast<uint8_t>(~pin_mask);
            break;
        case kGpba02bGpioModeInputPullUp:
            buf_val |= pin_mask;
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeOutputPushPull:
            dir_val |= pin_mask;
            att_val &= static_cast<uint8_t>(~pin_mask);
            break;
        case kGpba02bGpioModeOutputPushPullInverted:
            dir_val |= pin_mask;
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeOutputOpenDrainNmos:
            buf_val &= static_cast<uint8_t>(~pin_mask);
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val &= static_cast<uint8_t>(~pin_mask);
            break;
        case kGpba02bGpioModeOutputOpenDrainPmos:
            buf_val &= static_cast<uint8_t>(~pin_mask);
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeWiredAnd:
            buf_val |= pin_mask;
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeWiredOr:
            buf_val |= pin_mask;
            dir_val &= static_cast<uint8_t>(~pin_mask);
            att_val &= static_cast<uint8_t>(~pin_mask);
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(WriteRegister(buf_reg, buf_val), TAG, "Failed to write BUF register");
    ESP_RETURN_ON_ERROR(WriteRegister(att_reg, att_val), TAG, "Failed to write ATT register");
    ESP_RETURN_ON_ERROR(WriteRegister(dir_reg, dir_val), TAG, "Failed to write DIR register");

    for (uint8_t i = 0; i < GPBA02B_PINS_PER_PORT; ++i) {
        if ((pin_mask & (1U << i)) != 0) {
            pin_mode_[port][i] = mode;
        }
    }

    return ESP_OK;
}

/**
 * @brief Configure the GPIO mode for a single unified pin.
 */
esp_err_t Gpba02b::SetPinMode(Gpba02bPin pin, Gpba02bGpioMode mode) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(DecodePin(pin, &port, &bit_index), TAG, "Invalid pin");
    return SetGpioMode(port, static_cast<uint8_t>(1U << bit_index), mode);
}

/**
 * @brief Write an 8-bit output value to the entire port buffer register (BUFA/B/C).
 */
esp_err_t Gpba02b::WritePort(Gpba02bPort port, uint8_t value) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
    return WriteRegister(buf_reg, value);
}

/**
 * @brief Read the real-time 8-bit pad input state from the port data register (DATA/B/C).
 */
esp_err_t Gpba02b::ReadPort(Gpba02bPort port, uint8_t* value) {
    uint8_t dat_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortDatReg(port, &dat_reg), TAG, "Invalid port");
    return ReadRegister(dat_reg, value);
}

/**
 * @brief Read the 8-bit output buffer register value (BUFA/B/C) of the port.
 */
esp_err_t Gpba02b::ReadPortBuffer(Gpba02bPort port, uint8_t* value) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
    return ReadRegister(buf_reg, value);
}

/**
 * @brief Set specific bits high in the port buffer register using hardware OR acceleration.
 */
esp_err_t Gpba02b::SetPortMask(Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
    return WriteRegisterBitOp(buf_reg, kGpba02bBitOpOr, pin_mask);
}

/**
 * @brief Clear specific bits low in the port buffer register using hardware AND acceleration.
 */
esp_err_t Gpba02b::ClearPortMask(Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
    return WriteRegisterBitOp(buf_reg, kGpba02bBitOpAnd, static_cast<uint8_t>(~pin_mask));
}

/**
 * @brief Toggle specific bits in the port buffer register using hardware XOR acceleration.
 */
esp_err_t Gpba02b::TogglePortMask(Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
    return WriteRegisterBitOp(buf_reg, kGpba02bBitOpXor, pin_mask);
}

/**
 * @brief Set the output logic level (0 or 1) of a single pin according to its configured mode.
 */
esp_err_t Gpba02b::WritePin(Gpba02bPin pin, uint8_t level) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(DecodePin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t mask = static_cast<uint8_t>(1U << bit_index);
    Gpba02bGpioMode mode = pin_mode_[port][bit_index];

    switch (mode) {
        case kGpba02bGpioModeOutputOpenDrainNmos:
        case kGpba02bGpioModeWiredAnd: {
            uint8_t dir_reg = 0;
            uint8_t dir_val = 0;
            ESP_RETURN_ON_ERROR(GetPortDirReg(port, &dir_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(ReadRegister(dir_reg, &dir_val), TAG, "Failed to read DIR");
            if (level == 0) {
                dir_val |= mask;
            } else {
                dir_val &= static_cast<uint8_t>(~mask);
            }
            return WriteRegister(dir_reg, dir_val);
        }

        case kGpba02bGpioModeOutputOpenDrainPmos:
        case kGpba02bGpioModeWiredOr: {
            uint8_t dir_reg = 0;
            uint8_t dir_val = 0;
            ESP_RETURN_ON_ERROR(GetPortDirReg(port, &dir_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(ReadRegister(dir_reg, &dir_val), TAG, "Failed to read DIR");
            if (level != 0) {
                dir_val |= mask;
            } else {
                dir_val &= static_cast<uint8_t>(~mask);
            }
            return WriteRegister(dir_reg, dir_val);
        }

        default: {
            uint8_t buf_reg = 0;
            uint8_t buf_val = 0;
            ESP_RETURN_ON_ERROR(GetPortBufReg(port, &buf_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(ReadRegister(buf_reg, &buf_val), TAG, "Failed to read BUF");
            if (level != 0) {
                buf_val |= mask;
            } else {
                buf_val &= static_cast<uint8_t>(~mask);
            }
            return WriteRegister(buf_reg, buf_val);
        }
    }
}

/**
 * @brief Read the input logic level (0 or 1) of a single pin from DATA/B/C.
 */
esp_err_t Gpba02b::ReadPin(Gpba02bPin pin, uint8_t* level) {
    ESP_RETURN_ON_FALSE(level != nullptr, ESP_ERR_INVALID_ARG, TAG, "level pointer is null");

    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(DecodePin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t port_val = 0;
    ESP_RETURN_ON_ERROR(ReadPort(port, &port_val), TAG, "Failed to read port");
    *level = (port_val >> bit_index) & 0x01U;
    return ESP_OK;
}

/**
 * @brief Toggle the output state of a single pin using hardware XOR acceleration.
 */
esp_err_t Gpba02b::TogglePin(Gpba02bPin pin) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(DecodePin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t mask = static_cast<uint8_t>(1U << bit_index);
    Gpba02bGpioMode mode = pin_mode_[port][bit_index];

    switch (mode) {
        case kGpba02bGpioModeOutputOpenDrainNmos:
        case kGpba02bGpioModeOutputOpenDrainPmos:
        case kGpba02bGpioModeWiredAnd:
        case kGpba02bGpioModeWiredOr: {
            uint8_t dir_reg = 0;
            ESP_RETURN_ON_ERROR(GetPortDirReg(port, &dir_reg), TAG, "Invalid port");
            return WriteRegisterBitOp(dir_reg, kGpba02bBitOpXor, mask);
        }
        default:
            return TogglePortMask(port, mask);
    }
}

/**
 * @brief Set the PWM clock source divider for Port A or Port C (Register 0x1B).
 */
esp_err_t Gpba02b::SetPwmClockDiv(Gpba02bPort port, Gpba02bPwmClkDiv clk_div) {
    ESP_RETURN_ON_FALSE(clk_div <= kGpba02bPwmClkDiv256, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid PWM clock divider %u", static_cast<unsigned>(clk_div));
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t next_val = pwm_clk_ctrl_;
    switch (port) {
        case kGpba02bPortA:
            next_val &= static_cast<uint8_t>(~GPBA02B_PA_PWM_DIV_MASK);
            next_val |=
                static_cast<uint8_t>((static_cast<uint8_t>(clk_div) << GPBA02B_PA_PWM_DIV_SHIFT) &
                                     GPBA02B_PA_PWM_DIV_MASK);
            break;
        case kGpba02bPortC:
            next_val &= static_cast<uint8_t>(~GPBA02B_PC_PWM_DIV_MASK);
            next_val |=
                static_cast<uint8_t>((static_cast<uint8_t>(clk_div) << GPBA02B_PC_PWM_DIV_SHIFT) &
                                     GPBA02B_PC_PWM_DIV_MASK);
            break;
        default:
            ESP_LOGE(TAG, "Port %u does not support PWM", static_cast<unsigned>(port));
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_PWMCK_CTRL, next_val), TAG,
                        "Failed to write PWMCK_CTRL");
    pwm_clk_ctrl_ = next_val;
    return ESP_OK;
}

/**
 * @brief Enable or disable PWM output on a single PWM channel (PWM0 ~ PWM15).
 */
esp_err_t Gpba02b::EnablePwmChannel(Gpba02bPwmChannel channel, bool enable) {
    uint8_t raw_ch = static_cast<uint8_t>(channel);
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_PWM_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid PWM channel %u", raw_ch);

    if (raw_ch < GPBA02B_PINS_PER_PORT) {
        return EnablePwmMask(kGpba02bPortA, static_cast<uint8_t>(1U << raw_ch), enable);
    }
    return EnablePwmMask(kGpba02bPortC,
                         static_cast<uint8_t>(1U << (raw_ch - GPBA02B_PINS_PER_PORT)), enable);
}

/**
 * @brief Enable or disable multiple PWM channels on Port A or Port C via bitmask.
 */
esp_err_t Gpba02b::EnablePwmMask(Gpba02bPort port, uint8_t channel_mask, bool enable) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    switch (port) {
        case kGpba02bPortA: {
            uint8_t next_val = enable ? static_cast<uint8_t>(pa_pwm_en_ | channel_mask)
                                      : static_cast<uint8_t>(pa_pwm_en_ & ~channel_mask);
            ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_PA_PWM_EN, next_val), TAG,
                                "Failed to write PA_PWM_EN");
            pa_pwm_en_ = next_val;
            return ESP_OK;
        }
        case kGpba02bPortC: {
            uint8_t next_val = enable ? static_cast<uint8_t>(pc_pwm_en_ | channel_mask)
                                      : static_cast<uint8_t>(pc_pwm_en_ & ~channel_mask);
            ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_PC_PWM_EN, next_val), TAG,
                                "Failed to write PC_PWM_EN");
            pc_pwm_en_ = next_val;
            return ESP_OK;
        }
        default:
            ESP_LOGE(TAG, "Port %u does not support PWM", static_cast<unsigned>(port));
            return ESP_ERR_INVALID_ARG;
    }
}

/**
 * @brief Set the 256-step PWM duty cycle (0x00 ~ 0xFF) for a PWM channel.
 */
esp_err_t Gpba02b::SetPwmDuty(Gpba02bPwmChannel channel, uint8_t duty) {
    uint8_t duty_reg = 0;
    ESP_RETURN_ON_ERROR(GetPwmDutyReg(channel, &duty_reg), TAG, "Invalid PWM channel");
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    // Per datasheet Section 5.9: when Device=1, writing PC7 duty (0x3F) produces command byte 0xFF.
    // Software reset must be disabled first so writing 0x3F does not reset the chip.
    if (device_id_ == kGpba02bDevice1 && channel == kGpba02bPwm15 &&
        (cr_swrst_ctrl_ & GPBA02B_SWRST_DISABLE_BIT) == 0) {
        ESP_RETURN_ON_ERROR(SetSoftwareResetDisabled(true), TAG,
                            "Failed to disable software reset before writing PC7 duty");
    }

    ESP_RETURN_ON_ERROR(WriteRegister(duty_reg, duty), TAG, "Failed to write PWM duty");
    pwm_duty_[channel] = duty;
    return ESP_OK;
}

/**
 * @brief Set the PWM duty cycle by percentage (0 ~ 100%) for a PWM channel.
 */
esp_err_t Gpba02b::SetPwmPercent(Gpba02bPwmChannel channel, uint8_t duty_percent) {
    uint8_t duty_raw = 0xFF;
    if (duty_percent < 100) {
        duty_raw = static_cast<uint8_t>((static_cast<uint32_t>(duty_percent) * 255U + 50U) / 100U);
    }
    return SetPwmDuty(channel, duty_raw);
}

/**
 * @brief Get the cached PWM duty cycle (0x00 ~ 0xFF) for a PWM channel.
 */
uint8_t Gpba02b::GetPwmDuty(Gpba02bPwmChannel channel) const {
    uint8_t raw_ch = static_cast<uint8_t>(channel);
    if (raw_ch >= GPBA02B_PWM_CHANNEL_COUNT) {
        return 0;
    }
    return pwm_duty_[raw_ch];
}

/**
 * @brief Set whether the PWM output duty polarity is inverted via ATTx (Section 5.5.1).
 */
esp_err_t Gpba02b::SetPwmPolarityInverted(Gpba02bPwmChannel channel, bool inverted) {
    uint8_t raw_ch = static_cast<uint8_t>(channel);
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_PWM_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid PWM channel %u", raw_ch);

    uint8_t att_reg = (raw_ch < GPBA02B_PINS_PER_PORT) ? GPBA02B_REG_ATTA : GPBA02B_REG_ATTC;
    uint8_t bit_mask = static_cast<uint8_t>(1U << (raw_ch % GPBA02B_PINS_PER_PORT));

    if (inverted) {
        return WriteRegisterBitOp(att_reg, kGpba02bBitOpOr, bit_mask);
    }
    return WriteRegisterBitOp(att_reg, kGpba02bBitOpAnd, static_cast<uint8_t>(~bit_mask));
}

/**
 * @brief Configure the constant current sink function and current level for Port A or Port C.
 */
esp_err_t Gpba02b::ConfigureCurrentSink(Gpba02bPort port, bool enable,
                                        Gpba02bCurrentSinkLevel level) {
    ESP_RETURN_ON_FALSE(level <= kGpba02bCurrentSink7mA, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid current sink level %u", static_cast<unsigned>(level));
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t next_val = cr_swrst_ctrl_;
    switch (port) {
        case kGpba02bPortA:
            next_val &= static_cast<uint8_t>(~(GPBA02B_PA_CR_EN_BIT | GPBA02B_PA_CR_SEL_MASK));
            next_val |= static_cast<uint8_t>(
                (static_cast<uint8_t>(level) << GPBA02B_PA_CR_SEL_SHIFT) & GPBA02B_PA_CR_SEL_MASK);
            if (enable) {
                next_val |= GPBA02B_PA_CR_EN_BIT;
            }
            break;
        case kGpba02bPortC:
            next_val &= static_cast<uint8_t>(~(GPBA02B_PC_CR_EN_BIT | GPBA02B_PC_CR_SEL_MASK));
            next_val |= static_cast<uint8_t>(
                (static_cast<uint8_t>(level) << GPBA02B_PC_CR_SEL_SHIFT) & GPBA02B_PC_CR_SEL_MASK);
            if (enable) {
                next_val |= GPBA02B_PC_CR_EN_BIT;
            }
            break;
        default:
            ESP_LOGE(TAG, "Port %u does not support constant current sink",
                     static_cast<unsigned>(port));
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_CR_SWRST_CTRL, next_val), TAG,
                        "Failed to write CR_SWRST_CTRL");
    cr_swrst_ctrl_ = next_val;
    return ESP_OK;
}

/**
 * @brief Enable PWM channels with constant current sink following the datasheet Section 5.6
 *        enabling sequence (Unlock -> Enable & select current sink -> Enable PWM -> Wait 200us).
 */
esp_err_t Gpba02b::ConfigurePwmWithCurrentSink(Gpba02bPort port, uint8_t channel_mask,
                                               Gpba02bCurrentSinkLevel level,
                                               Gpba02bPwmClkDiv clk_div) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");
    ESP_RETURN_ON_ERROR(SetPwmClockDiv(port, clk_div), TAG, "Failed to set PWM clock divider");
    ESP_RETURN_ON_ERROR(ConfigureCurrentSink(port, true, level), TAG,
                        "Failed to enable constant current sink");
    ESP_RETURN_ON_ERROR(EnablePwmMask(port, channel_mask, true), TAG,
                        "Failed to enable PWM channels");

    esp_rom_delay_us(GPBA02B_CURRENT_SINK_STABILIZE_US);
    return ESP_OK;
}

/**
 * @brief Configure the trigger edge and enable state for an interrupt source (PA0 ~ PA3).
 */
esp_err_t Gpba02b::ConfigureEdgeInterrupt(Gpba02bEdgeSource source, Gpba02bEdgeType edge_type,
                                          bool enable) {
    ESP_RETURN_ON_ERROR(SetEdgeTriggerType(source, edge_type), TAG,
                        "Failed to set interrupt edge type");
    return EnableEdgeInterrupt(source, enable);
}

/**
 * @brief Set the trigger edge (rising or falling) for an interrupt source (Register 0x23).
 */
esp_err_t Gpba02b::SetEdgeTriggerType(Gpba02bEdgeSource source, Gpba02bEdgeType edge_type) {
    uint8_t raw_src = static_cast<uint8_t>(source);
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid edge interrupt source %u", raw_src);
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t bit_mask = static_cast<uint8_t>(1U << (raw_src + GPBA02B_INT_EDGE_SHIFT));
    uint8_t next_val = edge_cmos_ctrl_;

    switch (edge_type) {
        case kGpba02bEdgeRising:
            next_val &= static_cast<uint8_t>(~bit_mask);
            break;
        case kGpba02bEdgeFalling:
            next_val |= bit_mask;
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_EDGE_CMOS_CTRL, next_val), TAG,
                        "Failed to write EDGE_CMOS_CTRL");
    edge_cmos_ctrl_ = next_val;
    return ESP_OK;
}

/**
 * @brief Enable or disable a single edge interrupt source (Register 0x0B B[3:0]).
 */
esp_err_t Gpba02b::EnableEdgeInterrupt(Gpba02bEdgeSource source, bool enable) {
    uint8_t raw_src = static_cast<uint8_t>(source);
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid edge interrupt source %u", raw_src);
    return EnableEdgeInterruptMask(static_cast<uint8_t>(1U << raw_src), enable);
}

/**
 * @brief Enable or disable multiple edge interrupt sources using a 4-bit mask (B[3:0]).
 */
esp_err_t Gpba02b::EnableEdgeInterruptMask(uint8_t source_mask, bool enable) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t masked = source_mask & GPBA02B_INT_EN_MASK;
    uint8_t next_en = enable ? static_cast<uint8_t>(int_en_mask_ | masked)
                             : static_cast<uint8_t>(int_en_mask_ & ~masked);

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_INT_CTRL, next_en), TAG,
                        "Failed to write INT_CTRL");
    int_en_mask_ = next_en;
    return ESP_OK;
}

/**
 * @brief Read the 4-bit interrupt pending flag mask (bit 0~3 for PA0~PA3) from Register 0x0B.
 */
esp_err_t Gpba02b::GetEdgeInterruptFlags(uint8_t* flags) {
    ESP_RETURN_ON_FALSE(flags != nullptr, ESP_ERR_INVALID_ARG, TAG, "flags pointer is null");
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t reg_val = 0;
    ESP_RETURN_ON_ERROR(ReadRegister(GPBA02B_REG_INT_CTRL, &reg_val), TAG,
                        "Failed to read INT_CTRL");
    *flags = (reg_val & GPBA02B_INT_FLAG_MASK) >> GPBA02B_INT_FLAG_SHIFT;
    return ESP_OK;
}

/**
 * @brief Check whether a specific edge interrupt source is currently triggered.
 */
esp_err_t Gpba02b::IsEdgeInterruptTriggered(Gpba02bEdgeSource source, bool* triggered) {
    ESP_RETURN_ON_FALSE(triggered != nullptr, ESP_ERR_INVALID_ARG, TAG,
                        "triggered pointer is null");
    uint8_t raw_src = static_cast<uint8_t>(source);
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid edge interrupt source %u", raw_src);

    uint8_t flags = 0;
    ESP_RETURN_ON_ERROR(GetEdgeInterruptFlags(&flags), TAG, "Failed to read interrupt flags");
    *triggered = ((flags & (1U << raw_src)) != 0);
    return ESP_OK;
}

/**
 * @brief Clear pending interrupt flags specified by a 4-bit mask (bit 0~3 for PA0~PA3).
 */
esp_err_t Gpba02b::ClearEdgeInterruptFlags(uint8_t source_mask) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t clear_bits = static_cast<uint8_t>((source_mask & 0x0F) << GPBA02B_INT_FLAG_SHIFT);
    uint8_t reg_val = static_cast<uint8_t>(clear_bits | (int_en_mask_ & GPBA02B_INT_EN_MASK));
    return WriteRegister(GPBA02B_REG_INT_CTRL, reg_val);
}

/**
 * @brief Clear the pending interrupt flag for a single edge interrupt source.
 */
esp_err_t Gpba02b::ClearEdgeInterruptFlag(Gpba02bEdgeSource source) {
    uint8_t raw_src = static_cast<uint8_t>(source);
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid edge interrupt source %u", raw_src);
    return ClearEdgeInterruptFlags(static_cast<uint8_t>(1U << raw_src));
}

/**
 * @brief Enable or disable a built-in CMOS inverter channel on Port B (Register 0x23 B[3:0]).
 */
esp_err_t Gpba02b::EnableCmosInverter(Gpba02bCmosChannel channel, bool enable) {
    uint8_t raw_ch = static_cast<uint8_t>(channel);
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_CMOS_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid CMOS inverter channel %u", raw_ch);
    return EnableCmosInverterMask(static_cast<uint8_t>(1U << raw_ch), enable);
}

/**
 * @brief Enable or disable multiple built-in CMOS inverter channels using a 4-bit mask.
 */
esp_err_t Gpba02b::EnableCmosInverterMask(uint8_t channel_mask, bool enable) {
    ESP_RETURN_ON_ERROR(EnsureNewFunctionsUnlocked(), TAG, "Failed to unlock new functions");

    uint8_t masked = channel_mask & GPBA02B_CMOS_EN_MASK;
    uint8_t next_val = enable ? static_cast<uint8_t>(edge_cmos_ctrl_ | masked)
                              : static_cast<uint8_t>(edge_cmos_ctrl_ & ~masked);

    ESP_RETURN_ON_ERROR(WriteRegister(GPBA02B_REG_EDGE_CMOS_CTRL, next_val), TAG,
                        "Failed to write EDGE_CMOS_CTRL");
    edge_cmos_ctrl_ = next_val;
    return ESP_OK;
}
