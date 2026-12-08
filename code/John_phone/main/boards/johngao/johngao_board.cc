#include "bus/spi/spi_bus.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "device/extender/gpba02b.h"
#include "device/lcd/st7796/st7796_lcd.h"
#include "wifi_board.h"

#include <esp_log.h>

#define TAG "JohnGaoBoard"

class JohnGaoBoard : public WifiBoard {
private:
    SpiBus spi2_bus_;
    SpiBus spi3_bus_;
    Gpba02b* extender_ = nullptr;
    St7796Lcd* lcd_ = nullptr;

    /**
     * @brief Initialize the shared SPI2 and SPI3 buses.
     */
    void InitializeSpiBuses() {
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
    void InitializeDevices() {
        extender_ = new Gpba02b();

        // Hold power lock and enable audio amplifier/mic power rails via GPBA02B
        ESP_ERROR_CHECK(
            extender_->SetPinMode(kGpba02bPinPowerLock, kGpba02bGpioModeOutputPushPull));
        ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPowerLock, 1));

        ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinPdmEn, kGpba02bGpioModeOutputPushPull));
        ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinPdmEn, 1));

        ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinI2sEn, kGpba02bGpioModeOutputPushPull));
        ESP_ERROR_CHECK(extender_->WritePin(kGpba02bPinI2sEn, 1));

        // Configure PC1 (PWM9) with DIV32 and 12% duty (matching AI_Profile bsp_prepare_hw)
        ESP_ERROR_CHECK(extender_->SetPwmPolarityInverted(kGpba02bPwm9, false));
        ESP_ERROR_CHECK(extender_->EnablePwmChannel(kGpba02bPwm9, true));
        ESP_ERROR_CHECK(extender_->SetPwmClockDiv(kGpba02bPortC, kGpba02bPwmClkDiv32));
        ESP_ERROR_CHECK(extender_->SetPwmPercent(kGpba02bPwm9, 12));

        // Configure UP/DOWN buttons on PA0/PA1 as pull-up inputs
        ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinBtnUp, kGpba02bGpioModeInputPullUp));
        ESP_ERROR_CHECK(extender_->SetPinMode(kGpba02bPinBtnDn, kGpba02bGpioModeInputPullUp));

        lcd_ = new St7796Lcd(extender_);
    }

public:
    /**
     * @brief Construct the JohnGao board and initialize buses and devices.
     */
    JohnGaoBoard() {
        ESP_LOGI(TAG, "Initializing JohnGao board");
        InitializeSpiBuses();
        InitializeDevices();
    }

    /**
     * @brief Return the simplex audio codec with I2S speaker output and PDM microphone input.
     */
    virtual AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplexPdm audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                                  I2S_BCK_IO, I2S_WS_IO, I2S_DO_IO,
                                                  I2S_STD_SLOT_BOTH, PDM_CLK_IO, PDM_DATA_IO);
        return &audio_codec;
    }

    /**
     * @brief Return the LCD display instance managed by St7796Lcd.
     */
    virtual Display* GetDisplay() override {
        return (lcd_ != nullptr) ? lcd_->GetDisplay() : nullptr;
    }
};

DECLARE_BOARD(JohnGaoBoard);
