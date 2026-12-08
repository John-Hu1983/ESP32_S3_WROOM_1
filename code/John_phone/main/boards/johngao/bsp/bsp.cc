#include "bsp/bsp.h"
#include "config.h"
#include "desktop/desktop.h"

#include <esp_err.h>
#include <esp_log.h>

#define TAG "Bsp"

/**
 * @brief Return the global singleton Bsp instance.
 */
Bsp& Bsp::GetInstance() {
    static Bsp instance;
    return instance;
}

/**
 * @brief Initialize all board buses and peripheral devices.
 */
void Bsp::Initialize() {
    if (initialized_) {
        return;
    }

    ESP_LOGI(TAG, "Initializing JohnGao BSP");
    InitializeSpiBuses();
    InitializeDevices();
    initialized_ = true;
}

/**
 * @brief Initialize the shared SPI2 and SPI3 buses.
 */
void Bsp::InitializeSpiBuses() {
    SpiBusConfig spi2_cfg = {
        .host = SPI2_BUS_HOST,
        .sclk_pin = SPI2_SCK_PIN,
        .mosi_pin = SPI2_MOSI_PIN,
        .miso_pin = SPI2_MISO_PIN,
        .max_transfer_sz = SPI2_MAX_TRANSFER_SZ,
        .dma_chan = SPI_DMA_CH_AUTO,
    };
    ESP_ERROR_CHECK(spi2_bus_.Initialize(spi2_cfg));

    SpiBusConfig spi3_cfg = {
        .host = SPI3_BUS_HOST,
        .sclk_pin = SPI3_SCK_PIN,
        .mosi_pin = SPI3_MOSI_PIN,
        .miso_pin = SPI3_MISO_PIN,
        .max_transfer_sz = SPI3_MAX_TRANSFER_SZ,
        .dma_chan = SPI_DMA_CH_AUTO,
    };
    ESP_ERROR_CHECK(spi3_bus_.Initialize(spi3_cfg));
}

/**
 * @brief Initialize board peripheral devices mounted on the SPI buses.
 */
void Bsp::InitializeDevices() {
    extender_ = new Gpba02b();

    // Hold power lock and enable audio amplifier/mic power rails via GPBA02B
    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinPowerLock, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPowerLock, 1));

    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinPdmEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPdmEn, 1));

    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinI2sEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinI2sEn, 1));

    // Configure PC1 (PWM9) with DIV32 and 12% duty
    ESP_ERROR_CHECK(extender_->SetPwmPolarityInverted(kGpba02bPwm9, false));
    ESP_ERROR_CHECK(extender_->EnablePwmChannel(kGpba02bPwm9, true));
    ESP_ERROR_CHECK(extender_->SetPwmClockDiv(kGpba02bPortC, kGpba02bPwmClkDiv32));
    ESP_ERROR_CHECK(extender_->SetPwmPercent(kGpba02bPwm9, 12));

    // Configure UP/DOWN buttons on PA0/PA1 as pull-up inputs
    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinBtnUp, kGpba02bGpioModeInputPullUp));
    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinBtnDn, kGpba02bGpioModeInputPullUp));

    lcd_ = new St7796Lcd(extender_);
    ESP_ERROR_CHECK(Desktop::GetInstance().Initialize());
}

/**
 * @brief Return the GPBA02B I/O extender instance.
 */
Gpba02b* Bsp::GetExtender() const { return extender_; }

/**
 * @brief Return the ST7796 LCD wrapper instance.
 */
St7796Lcd* Bsp::GetLcd() const { return lcd_; }

/**
 * @brief Return the PNG asset decoder driver instance.
 */
PngDecoder* Bsp::GetPngDecoder() const { return &PngDecoder::GetInstance(); }
