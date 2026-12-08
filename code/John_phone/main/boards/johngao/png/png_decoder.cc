#include "png/png_decoder.h"

#include "assets.h"
#include "display.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#define LODEPNG_NO_COMPILE_CPP
#include <src/libs/lodepng/lodepng.h>
#include <string.h>

#define TAG "PngDecoder"

static const uint8_t kPngMagic[PNG_SIGNATURE_SIZE] = {
    0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU,
};

/**
 * @brief Private constructor to enforce singleton pattern.
 */
PngDecoder::PngDecoder() {}

/**
 * @brief Return the singleton PngDecoder instance.
 */
PngDecoder& PngDecoder::GetInstance() {
    static PngDecoder instance;
    return instance;
}

/**
 * @brief Initialize a PngImageBuffer structure to an empty state.
 */
void PngDecoder::InitImageBuffer(PngImageBuffer* image) {
    if (image == nullptr) {
        return;
    }
    memset(image, 0, sizeof(PngImageBuffer));
    image->format = kPngDecodeFormatRgb565;
}

/**
 * @brief Release pixel memory owned by a PngImageBuffer structure.
 */
void PngDecoder::FreeImageBuffer(PngImageBuffer* image) {
    if (image == nullptr) {
        return;
    }
    if (image->data != nullptr) {
        heap_caps_free(image->data);
        image->data = nullptr;
    }
    memset(image, 0, sizeof(PngImageBuffer));
}

/**
 * @brief Look up a raw PNG file inside the flash assets partition by name.
 */
esp_err_t PngDecoder::GetAssetPngData(const char* asset_name, const uint8_t** out_png_data,
                                      size_t* out_png_size) const {
    if (asset_name == nullptr || out_png_data == nullptr || out_png_size == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    void* ptr = nullptr;
    size_t size = 0;
    if (!Assets::GetInstance().GetAssetData(asset_name, ptr, size) || ptr == nullptr || size == 0) {
        ESP_LOGW(TAG, "Asset PNG not found in assets partition: %s", asset_name);
        return ESP_ERR_NOT_FOUND;
    }

    *out_png_data = static_cast<const uint8_t*>(ptr);
    *out_png_size = size;
    return ESP_OK;
}

/**
 * @brief Parse and validate the PNG header (signature + IHDR dimensions).
 */
esp_err_t PngDecoder::ReadPngHeader(const uint8_t* png_data, size_t png_size, uint32_t* out_width,
                                    uint32_t* out_height) const {
    if (png_data == nullptr || png_size < PNG_IHDR_MIN_SIZE) {
        return ESP_ERR_INVALID_ARG;
    }

    if (memcmp(png_data, kPngMagic, PNG_SIGNATURE_SIZE) != 0) {
        ESP_LOGE(TAG, "Invalid PNG magic header");
        return ESP_ERR_INVALID_CRC;
    }

    uint32_t width =
        (static_cast<uint32_t>(png_data[16]) << 24) | (static_cast<uint32_t>(png_data[17]) << 16) |
        (static_cast<uint32_t>(png_data[18]) << 8) | static_cast<uint32_t>(png_data[19]);
    uint32_t height =
        (static_cast<uint32_t>(png_data[20]) << 24) | (static_cast<uint32_t>(png_data[21]) << 16) |
        (static_cast<uint32_t>(png_data[22]) << 8) | static_cast<uint32_t>(png_data[23]);

    if (width == 0 || height == 0) {
        return ESP_ERR_INVALID_SIZE;
    }

    if (out_width != nullptr) {
        *out_width = width;
    }
    if (out_height != nullptr) {
        *out_height = height;
    }
    return ESP_OK;
}

/**
 * @brief Decode a PNG buffer in memory into an LVGL RGB565/RGB888 PngImageBuffer.
 */
esp_err_t PngDecoder::DecodeMemory(const uint8_t* png_data, size_t png_size, PngDecodeFormat format,
                                   PngImageBuffer* out_image) const {
    if (png_data == nullptr || out_image == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t hdr_w = 0;
    uint32_t hdr_h = 0;
    esp_err_t err = ReadPngHeader(png_data, png_size, &hdr_w, &hdr_h);
    if (err != ESP_OK) {
        return err;
    }

    unsigned decoded_w = 0;
    unsigned decoded_h = 0;
    lv_draw_buf_t* decoded_draw_buf = nullptr;

    unsigned lode_err = lodepng_decode32(reinterpret_cast<unsigned char**>(&decoded_draw_buf),
                                         &decoded_w, &decoded_h, png_data, png_size);
    if (lode_err != 0 || decoded_draw_buf == nullptr || decoded_draw_buf->data == nullptr) {
        if (decoded_draw_buf != nullptr) {
            lv_draw_buf_destroy(decoded_draw_buf);
        }
        ESP_LOGE(TAG, "lodepng_decode32 failed (err=%u)", lode_err);
        return ESP_FAIL;
    }

    size_t bytes_per_pixel = 2U;
    lv_color_format_t lv_cf = LV_COLOR_FORMAT_RGB565;
    switch (format) {
        case kPngDecodeFormatRgb565:
            bytes_per_pixel = 2U;
            lv_cf = LV_COLOR_FORMAT_RGB565;
            break;
        case kPngDecodeFormatRgb888:
            bytes_per_pixel = 3U;
            lv_cf = LV_COLOR_FORMAT_RGB888;
            break;
        default:
            lv_draw_buf_destroy(decoded_draw_buf);
            return ESP_ERR_INVALID_ARG;
    }

    size_t required_size =
        static_cast<size_t>(decoded_w) * static_cast<size_t>(decoded_h) * bytes_per_pixel;
    if (out_image->data == nullptr || out_image->capacity < required_size) {
        if (out_image->data != nullptr) {
            heap_caps_free(out_image->data);
            out_image->data = nullptr;
            out_image->capacity = 0;
        }
        out_image->data = static_cast<uint8_t*>(
            heap_caps_malloc(required_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (out_image->data == nullptr) {
            out_image->data =
                static_cast<uint8_t*>(heap_caps_malloc(required_size, MALLOC_CAP_8BIT));
        }
        if (out_image->data == nullptr) {
            lv_draw_buf_destroy(decoded_draw_buf);
            ESP_LOGE(TAG, "Failed to allocate %u bytes for decoded PNG",
                     static_cast<unsigned>(required_size));
            return ESP_ERR_NO_MEM;
        }
        out_image->capacity = required_size;
    }

    const uint8_t* src_rgba = decoded_draw_buf->data;
    size_t pixel_count = static_cast<size_t>(decoded_w) * static_cast<size_t>(decoded_h);

    switch (format) {
        case kPngDecodeFormatRgb565: {
            uint16_t* dst16 = reinterpret_cast<uint16_t*>(out_image->data);
            for (size_t i = 0; i < pixel_count; ++i) {
                uint8_t r = src_rgba[i * 4U + 0U];
                uint8_t g = src_rgba[i * 4U + 1U];
                uint8_t b = src_rgba[i * 4U + 2U];
                uint8_t a = src_rgba[i * 4U + 3U];
                if (a < 255U) {
                    r = static_cast<uint8_t>((r * a + PNG_DEFAULT_BG_R * (255U - a)) / 255U);
                    g = static_cast<uint8_t>((g * a + PNG_DEFAULT_BG_G * (255U - a)) / 255U);
                    b = static_cast<uint8_t>((b * a + PNG_DEFAULT_BG_B * (255U - a)) / 255U);
                }
                dst16[i] =
                    static_cast<uint16_t>(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
            }
            break;
        }
        case kPngDecodeFormatRgb888: {
            uint8_t* dst24 = out_image->data;
            for (size_t i = 0; i < pixel_count; ++i) {
                dst24[i * 3U + 0U] = src_rgba[i * 4U + 2U];
                dst24[i * 3U + 1U] = src_rgba[i * 4U + 1U];
                dst24[i * 3U + 2U] = src_rgba[i * 4U + 0U];
            }
            break;
        }
        default:
            break;
    }

    lv_draw_buf_destroy(decoded_draw_buf);

    out_image->width = decoded_w;
    out_image->height = decoded_h;
    out_image->data_size = required_size;
    out_image->format = format;

    memset(&out_image->lv_dsc, 0, sizeof(out_image->lv_dsc));
    out_image->lv_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    out_image->lv_dsc.header.cf = lv_cf;
    out_image->lv_dsc.header.flags = 0;
    out_image->lv_dsc.header.w = decoded_w;
    out_image->lv_dsc.header.h = decoded_h;
    out_image->lv_dsc.header.stride = decoded_w * bytes_per_pixel;
    out_image->lv_dsc.data_size = required_size;
    out_image->lv_dsc.data = out_image->data;

    return ESP_OK;
}

/**
 * @brief Locate a PNG file in the assets partition and decode it into RGB565 for LVGL.
 */
esp_err_t PngDecoder::DecodeAssetToRgb565(const char* asset_name, PngImageBuffer* out_image) const {
    const uint8_t* png_data = nullptr;
    size_t png_size = 0;
    esp_err_t err = GetAssetPngData(asset_name, &png_data, &png_size);
    if (err != ESP_OK) {
        return err;
    }

    err = DecodeMemory(png_data, png_size, kPngDecodeFormatRgb565, out_image);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Decoded asset PNG '%s' (%ux%u, %u bytes -> %u bytes RGB565)", asset_name,
                 static_cast<unsigned>(out_image->width), static_cast<unsigned>(out_image->height),
                 static_cast<unsigned>(png_size), static_cast<unsigned>(out_image->data_size));
    }
    return err;
}
