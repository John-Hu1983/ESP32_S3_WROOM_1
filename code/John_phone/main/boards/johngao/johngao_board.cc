#include "bsp/bsp.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "wifi_board.h"

#include <esp_log.h>

#define TAG "JohnGaoBoard"

class JohnGaoBoard : public WifiBoard {
public:
    /**
     * @brief Construct the JohnGao board and initialize the global BSP singleton.
     */
    JohnGaoBoard() {
        ESP_LOGI(TAG, "Initializing JohnGao board");
        Bsp::GetInstance().Initialize();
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
};

DECLARE_BOARD(JohnGaoBoard);
