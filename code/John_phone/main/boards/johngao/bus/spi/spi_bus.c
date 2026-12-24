#include "bus/spi/spi_bus.h"

#include <esp_check.h>
#include <esp_log.h>
#include <string.h>

#define TAG "SpiBus"

esp_err_t spi_init_bus(SpiBus* bus, const SpiBusConfig* config) {
    ESP_RETURN_ON_FALSE(bus && config, ESP_ERR_INVALID_ARG, TAG, "Missing SPI bus or configuration");
    if (bus->initialized) {
        ESP_LOGW(TAG, "SPI host %d is already initialized by this SpiBus instance", bus->host);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initialize SPI bus on host %d (SCK=%d, MOSI=%d, MISO=%d)", config->host, config->sclk_pin, config->mosi_pin, config->miso_pin);

    spi_bus_config_t buscfg = {0};
    buscfg.mosi_io_num = config->mosi_pin;
    buscfg.miso_io_num = config->miso_pin;
    buscfg.sclk_io_num = config->sclk_pin;
    buscfg.quadwp_io_num = GPIO_NUM_NC;
    buscfg.quadhd_io_num = GPIO_NUM_NC;
    buscfg.max_transfer_sz = config->max_transfer_sz;

    esp_err_t err = spi_bus_initialize(config->host, &buscfg, config->dma_chan);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to initialize SPI host %d", config->host);

    bus->host = config->host;
    bus->initialized = true;
    return ESP_OK;
}

esp_err_t spi_deinit_bus(SpiBus* bus) {
    ESP_RETURN_ON_FALSE(bus, ESP_ERR_INVALID_ARG, TAG, "Missing SPI bus");
    if (!bus->initialized) {
        return ESP_OK;
    }

    esp_err_t err = spi_bus_free(bus->host);
    if (err == ESP_OK) {
        bus->initialized = false;
    } else {
        ESP_LOGE(TAG, "Failed to free SPI host %d: %s", bus->host, esp_err_to_name(err));
    }
    return err;
}

esp_err_t spi_attach_device(SpiDevice* device, const SpiDeviceConfig* config) {
    ESP_RETURN_ON_FALSE(device && config, ESP_ERR_INVALID_ARG, TAG, "Missing SPI device or configuration");
    if (device->handle != NULL) {
        ESP_LOGW(TAG, "SPI device already attached on host %d", device->host);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Attach SPI device on host %d (CS=%d, clk=%d Hz, mode=%u)", config->host, config->cs_pin, config->clock_speed_hz, config->mode);

    const spi_device_interface_config_t devcfg = {
        .mode = config->mode,
        .clock_speed_hz = config->clock_speed_hz,
        .spics_io_num = config->cs_pin,
        .cs_ena_pretrans = config->cs_ena_pretrans,
        .cs_ena_posttrans = config->cs_ena_posttrans,
        .queue_size = config->queue_size,
    };
    esp_err_t err = spi_bus_add_device(config->host, &devcfg, &device->handle);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to add SPI device on host %d", config->host);

    device->host = config->host;
    return ESP_OK;
}

esp_err_t spi_detach_device(SpiDevice* device) {
    ESP_RETURN_ON_FALSE(device, ESP_ERR_INVALID_ARG, TAG, "Missing SPI device");
    if (device->handle == NULL) {
        return ESP_OK;
    }

    esp_err_t err = spi_bus_remove_device(device->handle);
    if (err == ESP_OK) {
        device->handle = NULL;
    } else {
        ESP_LOGE(TAG, "Failed to remove SPI device on host %d: %s", device->host, esp_err_to_name(err));
    }
    return err;
}

esp_err_t spi_transfer_data(SpiDevice* device, const uint8_t* tx_data, uint8_t* rx_data, size_t length) {
    ESP_RETURN_ON_FALSE(device && device->handle, ESP_ERR_INVALID_STATE, TAG, "SPI device not attached");
    ESP_RETURN_ON_FALSE(length > 0, ESP_ERR_INVALID_ARG, TAG, "Transfer length must be > 0");
    ESP_RETURN_ON_FALSE(tx_data != NULL || rx_data != NULL, ESP_ERR_INVALID_ARG, TAG, "Both tx_data and rx_data are null");

    spi_transaction_t trans = {0};
    trans.length = length * 8;

    if (length <= 4) {
        if (tx_data != NULL) {
            trans.flags |= SPI_TRANS_USE_TXDATA;
            memcpy(trans.tx_data, tx_data, length);
        }
        if (rx_data != NULL) {
            trans.flags |= SPI_TRANS_USE_RXDATA;
        }

        esp_err_t err = spi_device_transmit(device->handle, &trans);
        if (err == ESP_OK && rx_data != NULL) {
            memcpy(rx_data, trans.rx_data, length);
        }
        return err;
    }

    trans.tx_buffer = tx_data;
    trans.rx_buffer = rx_data;
    return spi_device_transmit(device->handle, &trans);
}

esp_err_t spi_write_frame16(SpiDevice* device, uint8_t byte0, uint8_t byte1) {
    ESP_RETURN_ON_FALSE(device && device->handle, ESP_ERR_INVALID_STATE, TAG, "SPI device not attached");

    spi_transaction_t trans = {0};
    trans.flags = SPI_TRANS_USE_TXDATA;
    trans.length = 16;
    trans.tx_data[0] = byte0;
    trans.tx_data[1] = byte1;

    return spi_device_transmit(device->handle, &trans);
}

esp_err_t spi_transfer_frame16(SpiDevice* device, uint8_t tx_byte0, uint8_t tx_byte1, uint8_t* rx_byte0, uint8_t* rx_byte1) {
    ESP_RETURN_ON_FALSE(device && device->handle, ESP_ERR_INVALID_STATE, TAG, "SPI device not attached");

    spi_transaction_t trans = {0};
    trans.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    trans.length = 16;
    trans.tx_data[0] = tx_byte0;
    trans.tx_data[1] = tx_byte1;

    esp_err_t err = spi_device_transmit(device->handle, &trans);
    if (err == ESP_OK) {
        if (rx_byte0 != NULL) {
            *rx_byte0 = trans.rx_data[0];
        }
        if (rx_byte1 != NULL) {
            *rx_byte1 = trans.rx_data[1];
        }
    }
    return err;
}

esp_err_t spi_attach_panel_io(SpiLcdDevice* device, const SpiLcdDeviceConfig* config) {
    ESP_RETURN_ON_FALSE(device && config, ESP_ERR_INVALID_ARG, TAG, "Missing LCD device or configuration");
    if (device->panel_io != NULL) {
        ESP_LOGW(TAG, "LCD panel IO already attached on host %d", device->host);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Attach LCD panel IO on host %d (CS=%d, DC=%d, clk=%d Hz, mode=%u)", config->host, config->cs_pin, config->dc_pin, config->clock_speed_hz, config->mode);

    if (config->cs_pin != GPIO_NUM_NC) {
        gpio_pullup_en(config->cs_pin);
    }
    if (config->dc_pin != GPIO_NUM_NC) {
        gpio_pullup_en(config->dc_pin);
    }

    esp_lcd_panel_io_spi_config_t io_config = {0};
    io_config.cs_gpio_num = config->cs_pin;
    io_config.dc_gpio_num = config->dc_pin;
    io_config.spi_mode = config->mode;
    io_config.pclk_hz = config->clock_speed_hz;
    io_config.trans_queue_depth = config->trans_queue_depth;
    io_config.lcd_cmd_bits = config->lcd_cmd_bits;
    io_config.lcd_param_bits = config->lcd_param_bits;
    io_config.cs_ena_pretrans = 2;
    io_config.cs_ena_posttrans = 2;

    esp_err_t err = esp_lcd_new_panel_io_spi(config->host, &io_config, &device->panel_io);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to create LCD panel IO on host %d", config->host);

    device->host = config->host;
    return ESP_OK;
}

esp_err_t spi_detach_panel_io(SpiLcdDevice* device) {
    ESP_RETURN_ON_FALSE(device, ESP_ERR_INVALID_ARG, TAG, "Missing LCD device");
    if (device->panel_io == NULL) {
        return ESP_OK;
    }

    esp_err_t err = esp_lcd_panel_io_del(device->panel_io);
    if (err == ESP_OK) {
        device->panel_io = NULL;
    } else {
        ESP_LOGE(TAG, "Failed to delete LCD panel IO on host %d: %s", device->host, esp_err_to_name(err));
    }
    return err;
}
