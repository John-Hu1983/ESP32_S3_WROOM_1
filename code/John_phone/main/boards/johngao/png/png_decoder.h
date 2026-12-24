#ifndef JOHNGAO_PNG_DECODER_H
#define JOHNGAO_PNG_DECODER_H

#include <esp_err.h>
#include <lvgl.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PNG_SIGNATURE_SIZE (8U)
#define PNG_IHDR_MIN_SIZE (24U)
#define PNG_DEFAULT_BG_R (0x14U)
#define PNG_DEFAULT_BG_G (0x1EU)
#define PNG_DEFAULT_BG_B (0x2EU)

/** Output pixel formats supported by the PNG decoder. */
typedef enum {
    kPngDecodeFormatRgb565 = 0,
    kPngDecodeFormatRgb888 = 1,
} PngDecodeFormat;

/** Owns decoded pixel storage; lv_dsc borrows that storage. */
typedef struct {
    uint8_t* data;
    size_t capacity;
    size_t data_size;
    uint32_t width;
    uint32_t height;
    PngDecodeFormat format;
    lv_image_dsc_t lv_dsc;
} PngImageBuffer;

/** Initialize an empty RGB565 buffer before first use, without freeing storage. */
void png_init_buffer(PngImageBuffer* image);

/** Free an initialized buffer's pixel storage and clear its descriptor. */
void png_free_buffer(PngImageBuffer* image);

/** Find the named flash asset and return a borrowed pointer and size. */
esp_err_t png_get_asset_data(const char* asset_name, const uint8_t** out_png_data, size_t* out_png_size);

/** Validate the PNG signature and read its nonzero dimensions into optional outputs. */
esp_err_t png_read_header(const uint8_t* png_data, size_t png_size, uint32_t* out_width, uint32_t* out_height);

/** Decode PNG bytes into an initialized image buffer, reusing its storage when possible. */
esp_err_t png_decode_memory(const uint8_t* png_data, size_t png_size, PngDecodeFormat format, PngImageBuffer* out_image);

/** Decode a named PNG asset into an initialized RGB565 image buffer. */
esp_err_t png_decode_asset_rgb565(const char* asset_name, PngImageBuffer* out_image);

#ifdef __cplusplus
}
#endif

#endif
