#include "bsp/bsp.h"
#include "bus/signal/signal_bus.h"
#include "config.h"
#include "desktop/desktop.h"

#include <esp_err.h>
#include <esp_log.h>

#define TAG "Bsp"

Bsp& Bsp::GetInstance() {
    static Bsp instance;
    return instance;
}

void Bsp::Initialize() {
    if (initialized_) {
        return;
    }

    ESP_LOGI(TAG, "Initializing JohnGao BSP");
    ESP_ERROR_CHECK(signal_init_bus());
    InitializeSerialBus();
    InitializeDevices();
    initialized_ = true;
}

void Bsp::InitializeSerialBus() {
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

void Bsp::InitializeDevices() {
    extender_ = new Gpba02b();

    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinPowerLock, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPowerLock, 1));

    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinPdmEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPdmEn, 1));

    ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinI2sEn, kGpba02bGpioModeOutputPushPull));
    ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinI2sEn, 1));

    ESP_ERROR_CHECK(extender_->SetPwmPolarityInverted(kGpba02bPwm9, false));
    ESP_ERROR_CHECK(extender_->EnablePwmChannel(kGpba02bPwm9, true));
    ESP_ERROR_CHECK(extender_->SetPwmClockDiv(kGpba02bPortC, kGpba02bPwmClkDiv32));
    ESP_ERROR_CHECK(extender_->SetPwmPercent(kGpba02bPwm9, 12));

    lcd_ = new St7796Lcd(extender_);
    ESP_ERROR_CHECK(Desktop::GetInstance().Initialize());
    ESP_ERROR_CHECK(buttons_.button_start_task(*extender_));
}

Gpba02b* Bsp::GetExtender() const { return extender_; }

St7796Lcd* Bsp::GetLcd() const { return lcd_; }

PngDecoder* Bsp::GetPngDecoder() const { return &PngDecoder::GetInstance(); }
