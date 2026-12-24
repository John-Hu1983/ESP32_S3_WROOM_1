#include "png/png_decoder.h"

#include "assets.h"

#include <esp_log.h>

#define TAG "PngDecoder"

esp_err_t png_get_asset_data(const char* asset_name, const uint8_t** out_png_data, size_t* out_png_size) {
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
