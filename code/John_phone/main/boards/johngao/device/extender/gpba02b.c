#include "device/extender/gpba02b.h"
#include <esp_check.h>
#include <esp_log.h>
#include <esp_rom_sys.h>
#include <string.h>

#define TAG "Gpba02b"

static uint8_t _gpba02b_build_command_byte(const Gpba02b* self, bool is_write, uint8_t reg_addr) {
    uint8_t cmd = reg_addr & GPBA02B_CMD_ADDR_MASK;
    if (is_write) {
        cmd |= GPBA02B_CMD_WRITE_BIT;
    }
    if (self->device_id == kGpba02bDevice1) {
        cmd |= GPBA02B_CMD_DEV1_BIT;
    }
    return cmd;
}

static esp_err_t _gpba02b_ensure_new_functions_unlocked(Gpba02b* self) {
    if (self->func_unlocked) {
        return ESP_OK;
    }
    return gpba02b_enable_new_functions(self);
}

static esp_err_t _gpba02b_get_port_buf_reg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != NULL, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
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

static esp_err_t _gpba02b_get_port_dir_reg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != NULL, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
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

static esp_err_t _gpba02b_get_port_att_reg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != NULL, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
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

static esp_err_t _gpba02b_get_port_dat_reg(Gpba02bPort port, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != NULL, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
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

static esp_err_t _gpba02b_get_pwm_duty_reg(Gpba02bPwmChannel channel, uint8_t* reg_addr) {
    ESP_RETURN_ON_FALSE(reg_addr != NULL, ESP_ERR_INVALID_ARG, TAG, "reg_addr is null");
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

static esp_err_t _gpba02b_decode_pin(Gpba02bPin pin, Gpba02bPort* port, uint8_t* bit_index) {
    ESP_RETURN_ON_FALSE(port != NULL && bit_index != NULL, ESP_ERR_INVALID_ARG, TAG, "Null output pointer");
    unsigned raw_pin = (unsigned)pin;
    ESP_RETURN_ON_FALSE(raw_pin < GPBA02B_TOTAL_PIN_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid pin %u", raw_pin);

    *port = (Gpba02bPort)(raw_pin / GPBA02B_PINS_PER_PORT);
    *bit_index = raw_pin % GPBA02B_PINS_PER_PORT;
    return ESP_OK;
}

static esp_err_t _gpba02b_lock_register_bus(Gpba02b* self) {
    ESP_RETURN_ON_FALSE(self && self->register_bus_mutex, ESP_ERR_INVALID_STATE, TAG, "Extender is not initialized");
    ESP_RETURN_ON_FALSE(xSemaphoreTake(self->register_bus_mutex, portMAX_DELAY) == pdTRUE, ESP_ERR_TIMEOUT, TAG, "Could not lock extender SPI bus");
    return ESP_OK;
}

esp_err_t gpba02b_init_device(Gpba02b* self, const SpiDeviceConfig* config, Gpba02bDeviceId device_id) {
    ESP_RETURN_ON_FALSE(self && config && (unsigned)device_id <= kGpba02bDevice1, ESP_ERR_INVALID_ARG, TAG, "Invalid extender configuration");
    ESP_RETURN_ON_FALSE(self->register_bus_mutex == NULL, ESP_ERR_INVALID_STATE, TAG, "Extender is already initialized");
    self->register_bus_mutex = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(self->register_bus_mutex, ESP_ERR_NO_MEM, TAG, "Could not create extender mutex");

    esp_err_t err = spi_attach_device(&self->spi, config);
    if (err != ESP_OK) {
        vSemaphoreDelete(self->register_bus_mutex);
        self->register_bus_mutex = NULL;
        return err;
    }
    self->device_id = device_id;
    return ESP_OK;
}

esp_err_t gpba02b_deinit_device(Gpba02b* self) {
    ESP_RETURN_ON_FALSE(self, ESP_ERR_INVALID_ARG, TAG, "Missing extender");
    if (!self->register_bus_mutex) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(spi_detach_device(&self->spi), TAG, "Could not detach extender");
    vSemaphoreDelete(self->register_bus_mutex);
    *self = (Gpba02b){0};
    return ESP_OK;
}

esp_err_t gpba02b_write_register(Gpba02b* self, uint8_t reg_addr, uint8_t data) {
    ESP_RETURN_ON_FALSE(reg_addr <= GPBA02B_CMD_ADDR_MASK, ESP_ERR_INVALID_ARG, TAG, "Invalid register address 0x%02X", reg_addr);
    ESP_RETURN_ON_ERROR(_gpba02b_lock_register_bus(self), TAG, "Cannot write extender register");
    esp_err_t err = spi_write_frame16(&self->spi, _gpba02b_build_command_byte(self, true, reg_addr), data);
    xSemaphoreGive(self->register_bus_mutex);
    return err;
}

esp_err_t gpba02b_read_register(Gpba02b* self, uint8_t reg_addr, uint8_t* data) {
    ESP_RETURN_ON_FALSE(data != NULL, ESP_ERR_INVALID_ARG, TAG, "data pointer is null");
    ESP_RETURN_ON_FALSE(reg_addr <= GPBA02B_CMD_ADDR_MASK, ESP_ERR_INVALID_ARG, TAG, "Invalid register address 0x%02X", reg_addr);
    ESP_RETURN_ON_ERROR(_gpba02b_lock_register_bus(self), TAG, "Cannot read extender register");
    esp_err_t err = spi_transfer_frame16(&self->spi, _gpba02b_build_command_byte(self, false, reg_addr), 0x00, NULL, data);
    xSemaphoreGive(self->register_bus_mutex);
    return err;
}

esp_err_t gpba02b_write_register_bit_op(Gpba02b* self, uint8_t base_reg_addr, Gpba02bBitOp bit_op, uint8_t data) {
    ESP_RETURN_ON_FALSE(base_reg_addr <= GPBA02B_REG_ATTC, ESP_ERR_INVALID_ARG, TAG, "Invalid base I/O register 0x%02X", base_reg_addr);

    uint8_t target_reg = (base_reg_addr & 0x0F) | (uint8_t)(bit_op);
    return gpba02b_write_register(self, target_reg, data);
}

esp_err_t gpba02b_software_reset(Gpba02b* self) {
    ESP_RETURN_ON_ERROR(_gpba02b_lock_register_bus(self), TAG, "Cannot reset extender");
    esp_err_t err = spi_write_frame16(&self->spi, GPBA02B_CMD_SW_RESET, 0x00);
    if (err == ESP_OK) {
        self->func_unlocked = false;
        self->int_en_mask = 0x00;
        self->cr_swrst_ctrl = 0x00;
        self->pa_pwm_en = 0x00;
        self->pc_pwm_en = 0x00;
        self->pwm_clk_ctrl = 0x00;
        self->edge_cmos_ctrl = 0x00;
        memset(self->pwm_duty, 0, sizeof(self->pwm_duty));
        memset(self->pin_mode, 0, sizeof(self->pin_mode));
    }
    xSemaphoreGive(self->register_bus_mutex);
    return err;
}

esp_err_t gpba02b_enable_new_functions(Gpba02b* self) {
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_FUNC_EN0, GPBA02B_FUNC_EN0_KEY), TAG,
                        "Failed unlock step 1 (0x03=0x55)");
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_FUNC_EN1, GPBA02B_FUNC_EN1_KEY), TAG,
                        "Failed unlock step 2 (0x07=0xAA)");
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_FUNC_EN0, GPBA02B_FUNC_EN0_KEY), TAG,
                        "Failed unlock step 3 (0x03=0x55)");
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_FUNC_EN1, GPBA02B_FUNC_EN1_KEY), TAG,
                        "Failed unlock step 4 (0x07=0xAA)");

    self->func_unlocked = true;
    return ESP_OK;
}

esp_err_t gpba02b_set_software_reset_disabled(Gpba02b* self, bool disabled) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t next_val = self->cr_swrst_ctrl;
    if (disabled) {
        next_val |= GPBA02B_SWRST_DISABLE_BIT;
    } else {
        next_val &= (uint8_t)(~GPBA02B_SWRST_DISABLE_BIT);
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_CR_SWRST_CTRL, next_val), TAG,
                        "Failed to update software reset control");
    self->cr_swrst_ctrl = next_val;
    return ESP_OK;
}

esp_err_t gpba02b_set_gpio_mode(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask, Gpba02bGpioMode mode) {
    if (pin_mask == 0) {
        return ESP_OK;
    }

    uint8_t buf_reg = 0;
    uint8_t dir_reg = 0;
    uint8_t att_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port for BUF");
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_dir_reg(port, &dir_reg), TAG, "Invalid port for DIR");
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_att_reg(port, &att_reg), TAG, "Invalid port for ATT");

    uint8_t buf_val = 0;
    uint8_t dir_val = 0;
    uint8_t att_val = 0;
    ESP_RETURN_ON_ERROR(gpba02b_read_register(self, buf_reg, &buf_val), TAG, "Failed to read BUF register");
    ESP_RETURN_ON_ERROR(gpba02b_read_register(self, dir_reg, &dir_val), TAG, "Failed to read DIR register");
    ESP_RETURN_ON_ERROR(gpba02b_read_register(self, att_reg, &att_val), TAG, "Failed to read ATT register");

    switch (mode) {
        case kGpba02bGpioModeInputFloating:
            buf_val &= (uint8_t)(~pin_mask);
            dir_val &= (uint8_t)(~pin_mask);
            att_val &= (uint8_t)(~pin_mask);
            break;
        case kGpba02bGpioModeInputPullDown:
            buf_val |= pin_mask;
            dir_val &= (uint8_t)(~pin_mask);
            att_val &= (uint8_t)(~pin_mask);
            break;
        case kGpba02bGpioModeInputPullUp:
            buf_val |= pin_mask;
            dir_val &= (uint8_t)(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeOutputPushPull:
            dir_val |= pin_mask;
            att_val &= (uint8_t)(~pin_mask);
            break;
        case kGpba02bGpioModeOutputPushPullInverted:
            dir_val |= pin_mask;
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeOutputOpenDrainNmos:
            buf_val &= (uint8_t)(~pin_mask);
            dir_val &= (uint8_t)(~pin_mask);
            att_val &= (uint8_t)(~pin_mask);
            break;
        case kGpba02bGpioModeOutputOpenDrainPmos:
            buf_val &= (uint8_t)(~pin_mask);
            dir_val &= (uint8_t)(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeWiredAnd:
            buf_val |= pin_mask;
            dir_val &= (uint8_t)(~pin_mask);
            att_val |= pin_mask;
            break;
        case kGpba02bGpioModeWiredOr:
            buf_val |= pin_mask;
            dir_val &= (uint8_t)(~pin_mask);
            att_val &= (uint8_t)(~pin_mask);
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, buf_reg, buf_val), TAG, "Failed to write BUF register");
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, att_reg, att_val), TAG, "Failed to write ATT register");
    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, dir_reg, dir_val), TAG, "Failed to write DIR register");

    for (uint8_t i = 0; i < GPBA02B_PINS_PER_PORT; ++i) {
        if ((pin_mask & (1U << i)) != 0) {
            self->pin_mode[port][i] = mode;
        }
    }

    return ESP_OK;
}

esp_err_t gpba02b_set_pin_mode(Gpba02b* self, Gpba02bPin pin, Gpba02bGpioMode mode) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_decode_pin(pin, &port, &bit_index), TAG, "Invalid pin");
    return gpba02b_set_gpio_mode(self, port, (uint8_t)(1U << bit_index), mode);
}

esp_err_t gpba02b_write_port(Gpba02b* self, Gpba02bPort port, uint8_t value) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
    return gpba02b_write_register(self, buf_reg, value);
}

esp_err_t gpba02b_read_port(Gpba02b* self, Gpba02bPort port, uint8_t* value) {
    uint8_t dat_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_dat_reg(port, &dat_reg), TAG, "Invalid port");
    return gpba02b_read_register(self, dat_reg, value);
}

esp_err_t gpba02b_read_port_buffer(Gpba02b* self, Gpba02bPort port, uint8_t* value) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
    return gpba02b_read_register(self, buf_reg, value);
}

esp_err_t gpba02b_set_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
    return gpba02b_write_register_bit_op(self, buf_reg, kGpba02bBitOpOr, pin_mask);
}

esp_err_t gpba02b_clear_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
    return gpba02b_write_register_bit_op(self, buf_reg, kGpba02bBitOpAnd, (uint8_t)(~pin_mask));
}

esp_err_t gpba02b_toggle_port_mask(Gpba02b* self, Gpba02bPort port, uint8_t pin_mask) {
    uint8_t buf_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
    return gpba02b_write_register_bit_op(self, buf_reg, kGpba02bBitOpXor, pin_mask);
}

esp_err_t gpba02b_write_pin(Gpba02b* self, Gpba02bPin pin, uint8_t level) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_decode_pin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t mask = (uint8_t)(1U << bit_index);
    Gpba02bGpioMode mode = self->pin_mode[port][bit_index];

    switch (mode) {
        case kGpba02bGpioModeOutputOpenDrainNmos:
        case kGpba02bGpioModeWiredAnd: {
            uint8_t dir_reg = 0;
            uint8_t dir_val = 0;
            ESP_RETURN_ON_ERROR(_gpba02b_get_port_dir_reg(port, &dir_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(gpba02b_read_register(self, dir_reg, &dir_val), TAG, "Failed to read DIR");
            if (level == 0) {
                dir_val |= mask;
            } else {
                dir_val &= (uint8_t)(~mask);
            }
            return gpba02b_write_register(self, dir_reg, dir_val);
        }

        case kGpba02bGpioModeOutputOpenDrainPmos:
        case kGpba02bGpioModeWiredOr: {
            uint8_t dir_reg = 0;
            uint8_t dir_val = 0;
            ESP_RETURN_ON_ERROR(_gpba02b_get_port_dir_reg(port, &dir_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(gpba02b_read_register(self, dir_reg, &dir_val), TAG, "Failed to read DIR");
            if (level != 0) {
                dir_val |= mask;
            } else {
                dir_val &= (uint8_t)(~mask);
            }
            return gpba02b_write_register(self, dir_reg, dir_val);
        }

        default: {
            uint8_t buf_reg = 0;
            uint8_t buf_val = 0;
            ESP_RETURN_ON_ERROR(_gpba02b_get_port_buf_reg(port, &buf_reg), TAG, "Invalid port");
            ESP_RETURN_ON_ERROR(gpba02b_read_register(self, buf_reg, &buf_val), TAG, "Failed to read BUF");
            if (level != 0) {
                buf_val |= mask;
            } else {
                buf_val &= (uint8_t)(~mask);
            }
            return gpba02b_write_register(self, buf_reg, buf_val);
        }
    }
}

esp_err_t gpba02b_read_pin(Gpba02b* self, Gpba02bPin pin, uint8_t* level) {
    ESP_RETURN_ON_FALSE(level != NULL, ESP_ERR_INVALID_ARG, TAG, "level pointer is null");

    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_decode_pin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t port_val = 0;
    ESP_RETURN_ON_ERROR(gpba02b_read_port(self, port, &port_val), TAG, "Failed to read port");
    *level = (port_val >> bit_index) & 0x01U;
    return ESP_OK;
}

esp_err_t gpba02b_toggle_pin(Gpba02b* self, Gpba02bPin pin) {
    Gpba02bPort port = kGpba02bPortA;
    uint8_t bit_index = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_decode_pin(pin, &port, &bit_index), TAG, "Invalid pin");

    uint8_t mask = (uint8_t)(1U << bit_index);
    Gpba02bGpioMode mode = self->pin_mode[port][bit_index];

    switch (mode) {
        case kGpba02bGpioModeOutputOpenDrainNmos:
        case kGpba02bGpioModeOutputOpenDrainPmos:
        case kGpba02bGpioModeWiredAnd:
        case kGpba02bGpioModeWiredOr: {
            uint8_t dir_reg = 0;
            ESP_RETURN_ON_ERROR(_gpba02b_get_port_dir_reg(port, &dir_reg), TAG, "Invalid port");
            return gpba02b_write_register_bit_op(self, dir_reg, kGpba02bBitOpXor, mask);
        }
        default:
            return gpba02b_toggle_port_mask(self, port, mask);
    }
}

esp_err_t gpba02b_set_pwm_clock_div(Gpba02b* self, Gpba02bPort port, Gpba02bPwmClkDiv clk_div) {
    ESP_RETURN_ON_FALSE((unsigned)clk_div <= kGpba02bPwmClkDiv256, ESP_ERR_INVALID_ARG, TAG, "Invalid PWM clock divider %u", (unsigned)(clk_div));
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t next_val = self->pwm_clk_ctrl;
    switch (port) {
        case kGpba02bPortA:
            next_val &= (uint8_t)(~GPBA02B_PA_PWM_DIV_MASK);
            next_val |= (uint8_t)(((uint8_t)(clk_div) << GPBA02B_PA_PWM_DIV_SHIFT) & GPBA02B_PA_PWM_DIV_MASK);
            break;
        case kGpba02bPortC:
            next_val &= (uint8_t)(~GPBA02B_PC_PWM_DIV_MASK);
            next_val |= (uint8_t)(((uint8_t)(clk_div) << GPBA02B_PC_PWM_DIV_SHIFT) & GPBA02B_PC_PWM_DIV_MASK);
            break;
        default:
            ESP_LOGE(TAG, "Port %u does not support PWM", (unsigned)(port));
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_PWMCK_CTRL, next_val), TAG,
                        "Failed to write PWMCK_CTRL");
    self->pwm_clk_ctrl = next_val;
    return ESP_OK;
}

esp_err_t gpba02b_enable_pwm_channel(Gpba02b* self, Gpba02bPwmChannel channel, bool enable) {
    unsigned raw_ch = (unsigned)channel;
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_PWM_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid PWM channel %u", raw_ch);

    if (raw_ch < GPBA02B_PINS_PER_PORT) {
        return gpba02b_enable_pwm_mask(self, kGpba02bPortA, (uint8_t)(1U << raw_ch), enable);
    }
    return gpba02b_enable_pwm_mask(self, kGpba02bPortC, (uint8_t)(1U << (raw_ch - GPBA02B_PINS_PER_PORT)), enable);
}

esp_err_t gpba02b_enable_pwm_mask(Gpba02b* self, Gpba02bPort port, uint8_t channel_mask, bool enable) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    switch (port) {
        case kGpba02bPortA: {
            uint8_t next_val = enable ? (uint8_t)(self->pa_pwm_en | channel_mask) : (uint8_t)(self->pa_pwm_en & ~channel_mask);
            ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_PA_PWM_EN, next_val), TAG,
                                "Failed to write PA_PWM_EN");
            self->pa_pwm_en = next_val;
            return ESP_OK;
        }
        case kGpba02bPortC: {
            uint8_t next_val = enable ? (uint8_t)(self->pc_pwm_en | channel_mask) : (uint8_t)(self->pc_pwm_en & ~channel_mask);
            ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_PC_PWM_EN, next_val), TAG,
                                "Failed to write PC_PWM_EN");
            self->pc_pwm_en = next_val;
            return ESP_OK;
        }
        default:
            ESP_LOGE(TAG, "Port %u does not support PWM", (unsigned)(port));
            return ESP_ERR_INVALID_ARG;
    }
}

esp_err_t gpba02b_set_pwm_duty(Gpba02b* self, Gpba02bPwmChannel channel, uint8_t duty) {
    uint8_t duty_reg = 0;
    ESP_RETURN_ON_ERROR(_gpba02b_get_pwm_duty_reg(channel, &duty_reg), TAG, "Invalid PWM channel");
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    if (self->device_id == kGpba02bDevice1 && channel == kGpba02bPwm15 && (self->cr_swrst_ctrl & GPBA02B_SWRST_DISABLE_BIT) == 0) {
        ESP_RETURN_ON_ERROR(gpba02b_set_software_reset_disabled(self, true), TAG,
                            "Failed to disable software reset before writing PC7 duty");
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, duty_reg, duty), TAG, "Failed to write PWM duty");
    self->pwm_duty[channel] = duty;
    return ESP_OK;
}

esp_err_t gpba02b_set_pwm_percent(Gpba02b* self, Gpba02bPwmChannel channel, uint8_t duty_percent) {
    uint8_t duty_raw = 0xFF;
    if (duty_percent < 100) {
        duty_raw = (uint8_t)(((uint32_t)(duty_percent) * 255U + 50U) / 100U);
    }
    return gpba02b_set_pwm_duty(self, channel, duty_raw);
}

uint8_t gpba02b_get_pwm_duty(const Gpba02b* self, Gpba02bPwmChannel channel) {
    unsigned raw_ch = (unsigned)channel;
    if (raw_ch >= GPBA02B_PWM_CHANNEL_COUNT) {
        ESP_LOGE(TAG, "Invalid PWM channel %u", raw_ch);
        return 0;
    }
    return self->pwm_duty[raw_ch];
}

esp_err_t gpba02b_set_pwm_polarity_inverted(Gpba02b* self, Gpba02bPwmChannel channel, bool inverted) {
    unsigned raw_ch = (unsigned)channel;
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_PWM_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid PWM channel %u", raw_ch);

    uint8_t att_reg = (raw_ch < GPBA02B_PINS_PER_PORT) ? GPBA02B_REG_ATTA : GPBA02B_REG_ATTC;
    uint8_t bit_mask = (uint8_t)(1U << (raw_ch % GPBA02B_PINS_PER_PORT));

    if (inverted) {
        return gpba02b_write_register_bit_op(self, att_reg, kGpba02bBitOpOr, bit_mask);
    }
    return gpba02b_write_register_bit_op(self, att_reg, kGpba02bBitOpAnd, (uint8_t)(~bit_mask));
}

esp_err_t gpba02b_configure_current_sink(Gpba02b* self, Gpba02bPort port, bool enable, Gpba02bCurrentSinkLevel level) {
    ESP_RETURN_ON_FALSE((unsigned)level <= kGpba02bCurrentSink7mA, ESP_ERR_INVALID_ARG, TAG, "Invalid current sink level %u", (unsigned)(level));
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t next_val = self->cr_swrst_ctrl;
    switch (port) {
        case kGpba02bPortA:
            next_val &= (uint8_t)(~(GPBA02B_PA_CR_EN_BIT | GPBA02B_PA_CR_SEL_MASK));
            next_val |= (uint8_t)(((uint8_t)(level) << GPBA02B_PA_CR_SEL_SHIFT) & GPBA02B_PA_CR_SEL_MASK);
            if (enable) {
                next_val |= GPBA02B_PA_CR_EN_BIT;
            }
            break;
        case kGpba02bPortC:
            next_val &= (uint8_t)(~(GPBA02B_PC_CR_EN_BIT | GPBA02B_PC_CR_SEL_MASK));
            next_val |= (uint8_t)(((uint8_t)(level) << GPBA02B_PC_CR_SEL_SHIFT) & GPBA02B_PC_CR_SEL_MASK);
            if (enable) {
                next_val |= GPBA02B_PC_CR_EN_BIT;
            }
            break;
        default:
            ESP_LOGE(TAG, "Port %u does not support constant current sink", (unsigned)(port));
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_CR_SWRST_CTRL, next_val), TAG,
                        "Failed to write CR_SWRST_CTRL");
    self->cr_swrst_ctrl = next_val;
    return ESP_OK;
}

esp_err_t gpba02b_configure_pwm_with_current_sink(Gpba02b* self, Gpba02bPort port, uint8_t channel_mask, Gpba02bCurrentSinkLevel level, Gpba02bPwmClkDiv clk_div) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");
    ESP_RETURN_ON_ERROR(gpba02b_set_pwm_clock_div(self, port, clk_div), TAG, "Failed to set PWM clock divider");
    ESP_RETURN_ON_ERROR(gpba02b_configure_current_sink(self, port, true, level), TAG,
                        "Failed to enable constant current sink");
    ESP_RETURN_ON_ERROR(gpba02b_enable_pwm_mask(self, port, channel_mask, true), TAG,
                        "Failed to enable PWM channels");

    esp_rom_delay_us(GPBA02B_CURRENT_SINK_STABILIZE_US);
    return ESP_OK;
}

esp_err_t gpba02b_configure_edge_interrupt(Gpba02b* self, Gpba02bEdgeSource source, Gpba02bEdgeType edge_type, bool enable) {
    ESP_RETURN_ON_ERROR(gpba02b_set_edge_trigger_type(self, source, edge_type), TAG,
                        "Failed to set interrupt edge type");
    return gpba02b_enable_edge_interrupt(self, source, enable);
}

esp_err_t gpba02b_set_edge_trigger_type(Gpba02b* self, Gpba02bEdgeSource source, Gpba02bEdgeType edge_type) {
    unsigned raw_src = (unsigned)source;
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid edge interrupt source %u", raw_src);
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t bit_mask = (uint8_t)(1U << (raw_src + GPBA02B_INT_EDGE_SHIFT));
    uint8_t next_val = self->edge_cmos_ctrl;

    switch (edge_type) {
        case kGpba02bEdgeRising:
            next_val &= (uint8_t)(~bit_mask);
            break;
        case kGpba02bEdgeFalling:
            next_val |= bit_mask;
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_EDGE_CMOS_CTRL, next_val), TAG,
                        "Failed to write EDGE_CMOS_CTRL");
    self->edge_cmos_ctrl = next_val;
    return ESP_OK;
}

esp_err_t gpba02b_enable_edge_interrupt(Gpba02b* self, Gpba02bEdgeSource source, bool enable) {
    unsigned raw_src = (unsigned)source;
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid edge interrupt source %u", raw_src);
    return gpba02b_enable_edge_interrupt_mask(self, (uint8_t)(1U << raw_src), enable);
}

esp_err_t gpba02b_enable_edge_interrupt_mask(Gpba02b* self, uint8_t source_mask, bool enable) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t masked = source_mask & GPBA02B_INT_EN_MASK;
    uint8_t next_en = enable ? (uint8_t)(self->int_en_mask | masked) : (uint8_t)(self->int_en_mask & ~masked);

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_INT_CTRL, next_en), TAG,
                        "Failed to write INT_CTRL");
    self->int_en_mask = next_en;
    return ESP_OK;
}

esp_err_t gpba02b_get_edge_interrupt_flags(Gpba02b* self, uint8_t* flags) {
    ESP_RETURN_ON_FALSE(flags != NULL, ESP_ERR_INVALID_ARG, TAG, "flags pointer is null");
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t reg_val = 0;
    ESP_RETURN_ON_ERROR(gpba02b_read_register(self, GPBA02B_REG_INT_CTRL, &reg_val), TAG,
                        "Failed to read INT_CTRL");
    *flags = (reg_val & GPBA02B_INT_FLAG_MASK) >> GPBA02B_INT_FLAG_SHIFT;
    return ESP_OK;
}

esp_err_t gpba02b_is_edge_interrupt_triggered(Gpba02b* self, Gpba02bEdgeSource source, bool* triggered) {
    ESP_RETURN_ON_FALSE(triggered != NULL, ESP_ERR_INVALID_ARG, TAG, "triggered pointer is null");
    unsigned raw_src = (unsigned)source;
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid edge interrupt source %u", raw_src);

    uint8_t flags = 0;
    ESP_RETURN_ON_ERROR(gpba02b_get_edge_interrupt_flags(self, &flags), TAG, "Failed to read interrupt flags");
    *triggered = ((flags & (1U << raw_src)) != 0);
    return ESP_OK;
}

esp_err_t gpba02b_clear_edge_interrupt_flags(Gpba02b* self, uint8_t source_mask) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t clear_bits = (uint8_t)((source_mask & 0x0F) << GPBA02B_INT_FLAG_SHIFT);
    uint8_t reg_val = (uint8_t)(clear_bits | (self->int_en_mask & GPBA02B_INT_EN_MASK));
    return gpba02b_write_register(self, GPBA02B_REG_INT_CTRL, reg_val);
}

esp_err_t gpba02b_clear_edge_interrupt_flag(Gpba02b* self, Gpba02bEdgeSource source) {
    unsigned raw_src = (unsigned)source;
    ESP_RETURN_ON_FALSE(raw_src < GPBA02B_EDGE_SOURCE_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid edge interrupt source %u", raw_src);
    return gpba02b_clear_edge_interrupt_flags(self, (uint8_t)(1U << raw_src));
}

esp_err_t gpba02b_enable_cmos_inverter(Gpba02b* self, Gpba02bCmosChannel channel, bool enable) {
    unsigned raw_ch = (unsigned)channel;
    ESP_RETURN_ON_FALSE(raw_ch < GPBA02B_CMOS_CHANNEL_COUNT, ESP_ERR_INVALID_ARG, TAG, "Invalid CMOS inverter channel %u", raw_ch);
    return gpba02b_enable_cmos_inverter_mask(self, (uint8_t)(1U << raw_ch), enable);
}

esp_err_t gpba02b_enable_cmos_inverter_mask(Gpba02b* self, uint8_t channel_mask, bool enable) {
    ESP_RETURN_ON_ERROR(_gpba02b_ensure_new_functions_unlocked(self), TAG, "Failed to unlock new functions");

    uint8_t masked = channel_mask & GPBA02B_CMOS_EN_MASK;
    uint8_t next_val = enable ? (uint8_t)(self->edge_cmos_ctrl | masked) : (uint8_t)(self->edge_cmos_ctrl & ~masked);

    ESP_RETURN_ON_ERROR(gpba02b_write_register(self, GPBA02B_REG_EDGE_CMOS_CTRL, next_val), TAG,
                        "Failed to write EDGE_CMOS_CTRL");
    self->edge_cmos_ctrl = next_val;
    return ESP_OK;
}
