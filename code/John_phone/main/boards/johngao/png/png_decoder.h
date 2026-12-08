#ifndef _PNG_DECODER_H_
#define _PNG_DECODER_H_

#include <esp_err.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// clang-format off
#define PNG_SIGNATURE_SIZE                      (8U)
#define PNG_IHDR_MIN_SIZE                       (24U)
#define PNG_DEFAULT_BG_R                        (0x14U)
#define PNG_DEFAULT_BG_G                        (0x1EU)
#define PNG_DEFAULT_BG_B                        (0x2EU)
// clang-format on

/**
 * @brief Output pixel format supported by the PNG asset decoder.
 */
enum PngDecodeFormat : uint8_t {
    kPngDecodeFormatRgb565 = 0,
    kPngDecodeFormatRgb888 = 1,
};

/**
 * @brief Decoded image buffer and LVGL image descriptor wrapper.
 */
struct PngImageBuffer {
    uint8_t* data;
    size_t capacity;
    size_t data_size;
    uint32_t width;
    uint32_t height;
    PngDecodeFormat format;
    lv_image_dsc_t lv_dsc;
};

/**
 * @brief Driver for locating PNG files in the flash assets partition and decoding
 *        them into LVGL-compatible RGB565/RGB888 buffers.
 */
class PngDecoder {
private:
    /**
     * @brief Private constructor to enforce singleton pattern.
     */
    PngDecoder();

    /**
     * @brief Destroy the PngDecoder instance.
     */
    ~PngDecoder() = default;

public:
    PngDecoder(const PngDecoder&) = delete;
    PngDecoder& operator=(const PngDecoder&) = delete;

    /**
     * @brief Return the singleton PngDecoder instance.
     */
    static PngDecoder& GetInstance();

    /**
     * @brief Initialize a PngImageBuffer structure to an empty state.
     */
    static void InitImageBuffer(PngImageBuffer* image);

    /**
     * @brief Release pixel memory owned by a PngImageBuffer structure.
     */
    static void FreeImageBuffer(PngImageBuffer* image);

    /**
     * @brief Look up a raw PNG file inside the flash assets partition by name.
     */
    esp_err_t GetAssetPngData(const char* asset_name, const uint8_t** out_png_data,
                              size_t* out_png_size) const;

    /**
     * @brief Parse and validate the PNG header (signature + IHDR dimensions).
     */
    esp_err_t ReadPngHeader(const uint8_t* png_data, size_t png_size, uint32_t* out_width,
                            uint32_t* out_height) const;

    /**
     * @brief Decode a PNG buffer in memory into an LVGL RGB565/RGB888 PngImageBuffer.
     */
    esp_err_t DecodeMemory(const uint8_t* png_data, size_t png_size, PngDecodeFormat format,
                           PngImageBuffer* out_image) const;

    /**
     * @brief Locate a PNG file in the assets partition and decode it into RGB565 for LVGL.
     */
    esp_err_t DecodeAssetToRgb565(const char* asset_name, PngImageBuffer* out_image) const;
};

#endif  // _PNG_DECODER_H_
