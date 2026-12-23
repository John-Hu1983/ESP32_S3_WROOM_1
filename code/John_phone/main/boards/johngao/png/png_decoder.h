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
    /*
    brief : Construct the singleton PNG decoder.
    argu in: None.
    argu out: None.
    */
    PngDecoder();

    /*
    brief : Destroy the PNG decoder singleton.
    argu in: None.
    argu out: None.
    */
    ~PngDecoder() = default;

public:
    /*
    brief : Prevent creation of a second decoder by copying the singleton.
    argu in: Source decoder.
    argu out: None; this constructor is deleted.
    */
    PngDecoder(const PngDecoder&) = delete;

    /*
    brief : Prevent replacement of the singleton by copy assignment.
    argu in: Source decoder.
    argu out: None; this operator is deleted.
    */
    PngDecoder& operator=(const PngDecoder&) = delete;

    /*
    brief : Access the shared PNG decoder.
    argu in: None.
    argu out: Reference to the decoder singleton.
    */
    static PngDecoder& GetInstance();

    /*
    brief : Initialize an image buffer before its first use without freeing pixel memory.
    argu in: None.
    argu out: image - empty RGB565 buffer descriptor; nullptr is ignored.
    */
    static void InitImageBuffer(PngImageBuffer* image);

    /*
    brief : Free the buffer's pixel memory and clear its descriptor.
    argu in: image - initialized buffer to release; nullptr is ignored.
    argu out: image - cleared buffer descriptor.
    */
    static void FreeImageBuffer(PngImageBuffer* image);

    /*
    brief : Find the raw PNG bytes in the mapped flash assets partition.
    argu in: asset_name - name of the asset to look up.
    argu out: out_png_data - borrowed PNG data; out_png_size - length in bytes.
              Returns ESP_OK or an error code.
    */
    esp_err_t GetAssetPngData(const char* asset_name, const uint8_t** out_png_data,
                              size_t* out_png_size) const;

    /*
    brief : Check the PNG signature and read nonzero dimensions from its header.
    argu in: png_data - PNG bytes; png_size - length in bytes.
    argu out: out_width, out_height - dimensions in pixels; either may be nullptr.
              Returns ESP_OK or an error code.
    */
    esp_err_t ReadPngHeader(const uint8_t* png_data, size_t png_size, uint32_t* out_width,
                            uint32_t* out_height) const;

    /*
    brief : Decode PNG bytes into LVGL pixels, reusing the destination storage when possible.
    argu in: png_data - PNG bytes; png_size - length in bytes; format - RGB565 or RGB888;
             out_image - initialized buffer whose storage may be reused or replaced.
    argu out: out_image - decoded pixels and LVGL descriptor on success.
              Returns ESP_OK or an error code.
    */
    esp_err_t DecodeMemory(const uint8_t* png_data, size_t png_size, PngDecodeFormat format,
                           PngImageBuffer* out_image) const;

    /*
    brief : Find a PNG asset and decode it into LVGL RGB565 pixels.
    argu in: asset_name - name to look up; out_image - initialized destination buffer.
    argu out: out_image - decoded pixels and LVGL descriptor on success.
              Returns ESP_OK or an error code.
    */
    esp_err_t DecodeAssetToRgb565(const char* asset_name, PngImageBuffer* out_image) const;
};

#endif  // _PNG_DECODER_H_
