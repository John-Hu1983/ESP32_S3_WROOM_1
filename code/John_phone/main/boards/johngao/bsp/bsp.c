#include "bsp/bsp.h"
#include "bus/signal/signal_bus.h"
#include "config.h"
#include "desktop/desktop.h"

#include <esp_err.h>
#include <esp_log.h>

#define TAG "Bsp"

static Bsp board_bsp;

static void _bsp_init_serial_buses(Bsp* self) {
    const SpiBusConfig spi2_cfg = {
        .host = SPI2_BUS_HOST,
        .sclk_pin = SPI2_SCK_PIN,
        .mosi_pin = SPI2_MOSI_PIN,
        .miso_pin = SPI2_MISO_PIN,
        .max_transfer_sz = SPI2_MAX_TRANSFER_SZ,
        .dma_chan = SPI_DMA_CH_AUTO,
    };
    ESP_ERROR_CHECK(spi_init_bus(&self->spi2, &spi2_cfg));

    const SpiBusConfig spi3_cfg = {
        .host = SPI3_BUS_HOST,
        .sclk_pin = SPI3_SCK_PIN,
        .mosi_pin = SPI3_MOSI_PIN,
        .miso_pin = SPI3_MISO_PIN,
        .max_transfer_sz = SPI3_MAX_TRANSFER_SZ,
        .dma_chan = SPI_DMA_CH_AUTO,
    };
    ESP_ERROR_CHECK(spi_init_bus(&self->spi3, &spi3_cfg));
}

static void _bsp_init_devices(Bsp* self) {
    Gpba02b* extender = &self->extender;
    const SpiDeviceConfig extender_cfg = {
        .host = EXTENDER_SPI_HOST,
        .cs_pin = EXTENDER_SPI_CS_PIN,
        .clock_speed_hz = EXTENDER_SPI_CLK_HZ,
        .mode = EXTENDER_SPI_MODE,
        .cs_ena_pretrans = 0,
        .cs_ena_posttrans = 0,
        .queue_size = 4,
    };
    ESP_ERROR_CHECK(gpba02b_init_device(extender, &extender_cfg, kGpba02bDevice0));

    ESP_ERROR_CHECK(gpba02b_set_pin_mode(extender, kGpba02bPinPowerLock, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinPowerLock, 1));

    ESP_ERROR_CHECK(gpba02b_set_pin_mode(extender, kGpba02bPinPdmEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinPdmEn, 1));

    ESP_ERROR_CHECK(gpba02b_set_pin_mode(extender, kGpba02bPinI2sEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(gpba02b_write_pin(extender, kGpba02bPinI2sEn, 1));

    ESP_ERROR_CHECK(gpba02b_set_pwm_polarity_inverted(extender, kGpba02bPwm9, false));
    ESP_ERROR_CHECK(gpba02b_enable_pwm_channel(extender, kGpba02bPwm9, true));
    ESP_ERROR_CHECK(gpba02b_set_pwm_clock_div(extender, kGpba02bPortC, kGpba02bPwmClkDiv32));
    ESP_ERROR_CHECK(gpba02b_set_pwm_percent(extender, kGpba02bPwm9, 12));

    st7796_init_lcd(&self->lcd, extender);
    ESP_ERROR_CHECK(desktop_init_ui(desktop_get_instance()));
    ESP_ERROR_CHECK(button_start_task(&self->buttons, extender));
}

void bsp_init_board(void) {
    if (board_bsp.initialized) {
        return;
    }

    ESP_LOGI(TAG, "Initializing JohnGao BSP");
    ESP_ERROR_CHECK(signal_init_bus());
    _bsp_init_serial_buses(&board_bsp);
    _bsp_init_devices(&board_bsp);
    board_bsp.initialized = true;
}

Gpba02b* bsp_get_extender(void) {
    return board_bsp.extender.spi.handle ? &board_bsp.extender : NULL;
}

St7796Lcd* bsp_get_lcd(void) {
    return board_bsp.lcd.display ? &board_bsp.lcd : NULL;
}
