#include "png/png_decoder.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <src/libs/lodepng/lodepng.h>
#include <string.h>

#define TAG "PngDecoder"

static const uint8_t kPngMagic[PNG_SIGNATURE_SIZE] = {
    0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU,
};

void png_init_buffer(PngImageBuffer* image) {
    if (image == NULL) {
        return;
    }
    memset(image, 0, sizeof(PngImageBuffer));
    image->format = kPngDecodeFormatRgb565;
}

void png_free_buffer(PngImageBuffer* image) {
    if (image == NULL) {
        return;
    }
    if (image->data != NULL) {
        heap_caps_free(image->data);
    }
    memset(image, 0, sizeof(PngImageBuffer));
}

esp_err_t png_read_header(const uint8_t* png_data, size_t png_size, uint32_t* out_width, uint32_t* out_height) {
    if (png_data == NULL || png_size < PNG_IHDR_MIN_SIZE) {
        return ESP_ERR_INVALID_ARG;
    }

    if (memcmp(png_data, kPngMagic, PNG_SIGNATURE_SIZE) != 0) {
        ESP_LOGE(TAG, "Invalid PNG magic header");
        return ESP_ERR_INVALID_CRC;
    }

    uint32_t width = ((uint32_t)png_data[16] << 24) | ((uint32_t)png_data[17] << 16) | ((uint32_t)png_data[18] << 8) | (uint32_t)png_data[19];
    uint32_t height = ((uint32_t)png_data[20] << 24) | ((uint32_t)png_data[21] << 16) | ((uint32_t)png_data[22] << 8) | (uint32_t)png_data[23];

    if (width == 0 || height == 0) {
        return ESP_ERR_INVALID_SIZE;
    }

    if (out_width != NULL) {
        *out_width = width;
    }
    if (out_height != NULL) {
        *out_height = height;
    }
    return ESP_OK;
}

esp_err_t png_decode_memory(const uint8_t* png_data, size_t png_size, PngDecodeFormat format, PngImageBuffer* out_image) {
    if (png_data == NULL || out_image == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = png_read_header(png_data, png_size, NULL, NULL);
    if (err != ESP_OK) {
        return err;
    }

    unsigned decoded_w = 0;
    unsigned decoded_h = 0;
    unsigned char* decoded = NULL;
    unsigned lode_err = lodepng_decode32(&decoded, &decoded_w, &decoded_h, png_data, png_size);
    lv_draw_buf_t* decoded_draw_buf = (lv_draw_buf_t*)decoded;
    if (lode_err != 0 || decoded_draw_buf == NULL || decoded_draw_buf->data == NULL) {
        if (decoded_draw_buf != NULL) {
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

    size_t pixel_count = (size_t)decoded_w * decoded_h;
    size_t required_size = pixel_count * bytes_per_pixel;
    if (out_image->data == NULL || out_image->capacity < required_size) {
        if (out_image->data != NULL) {
            heap_caps_free(out_image->data);
            out_image->data = NULL;
            out_image->capacity = 0;
        }
        out_image->data = heap_caps_malloc(required_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (out_image->data == NULL) {
            out_image->data = heap_caps_malloc(required_size, MALLOC_CAP_8BIT);
        }
        if (out_image->data == NULL) {
            lv_draw_buf_destroy(decoded_draw_buf);
            ESP_LOGE(TAG, "Failed to allocate %zu bytes for decoded PNG", required_size);
            return ESP_ERR_NO_MEM;
        }
        out_image->capacity = required_size;
    }

    const uint8_t* src_rgba = decoded_draw_buf->data;

    switch (format) {
        case kPngDecodeFormatRgb565: {
            uint16_t* dst16 = (uint16_t*)out_image->data;
            for (size_t i = 0; i < pixel_count; ++i) {
                uint8_t r = src_rgba[i * 4U + 0U];
                uint8_t g = src_rgba[i * 4U + 1U];
                uint8_t b = src_rgba[i * 4U + 2U];
                uint8_t a = src_rgba[i * 4U + 3U];
                if (a < 255U) {
                    r = (uint8_t)((r * a + PNG_DEFAULT_BG_R * (255U - a)) / 255U);
                    g = (uint8_t)((g * a + PNG_DEFAULT_BG_G * (255U - a)) / 255U);
                    b = (uint8_t)((b * a + PNG_DEFAULT_BG_B * (255U - a)) / 255U);
                }
                dst16[i] = (uint16_t)(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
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

esp_err_t png_decode_asset_rgb565(const char* asset_name, PngImageBuffer* out_image) {
    const uint8_t* png_data = NULL;
    size_t png_size = 0;
    esp_err_t err = png_get_asset_data(asset_name, &png_data, &png_size);
    if (err != ESP_OK) {
        return err;
    }

    err = png_decode_memory(png_data, png_size, kPngDecodeFormatRgb565, out_image);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Decoded asset PNG '%s' (%ux%u, %zu bytes -> %zu bytes RGB565)", asset_name, (unsigned)out_image->width, (unsigned)out_image->height, png_size, out_image->data_size);
    }
    return err;
}
