#include "bus/spi/spi_bus.h"

#include <esp_check.h>
#include <esp_log.h>
#include <string.h>

#define TAG "SpiBus"

/**
 * @brief Construct and immediately initialize the physical SPI bus.
 */
SpiBus::SpiBus(const SpiBusConfig& config) { ESP_ERROR_CHECK(Initialize(config)); }

/**
 * @brief Construct and immediately initialize the physical SPI bus with pin parameters.
 */
SpiBus::SpiBus(spi_host_device_t host, gpio_num_t sclk_pin, gpio_num_t mosi_pin,
               gpio_num_t miso_pin, int max_transfer_sz) {
    SpiBusConfig config = {};
    config.host = host;
    config.sclk_pin = sclk_pin;
    config.mosi_pin = mosi_pin;
    config.miso_pin = miso_pin;
    config.max_transfer_sz = max_transfer_sz;
    config.dma_chan = SPI_DMA_CH_AUTO;
    ESP_ERROR_CHECK(Initialize(config));
}

/**
 * @brief Destroy the SpiBus object and free the underlying ESP-IDF SPI bus resources.
 */
SpiBus::~SpiBus() { Deinitialize(); }

/**
 * @brief Initialize the physical SPI bus with the specified configuration.
 */
esp_err_t SpiBus::Initialize(const SpiBusConfig& config) {
    if (initialized_) {
        ESP_LOGW(TAG, "SPI host %d is already initialized by this SpiBus instance", config.host);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Initialize SPI bus on host %d (SCK=%d, MOSI=%d, MISO=%d)", config.host,
             config.sclk_pin, config.mosi_pin, config.miso_pin);

    spi_bus_config_t buscfg = {};
    buscfg.mosi_io_num = config.mosi_pin;
    buscfg.miso_io_num = config.miso_pin;
    buscfg.sclk_io_num = config.sclk_pin;
    buscfg.quadwp_io_num = GPIO_NUM_NC;
    buscfg.quadhd_io_num = GPIO_NUM_NC;
    buscfg.max_transfer_sz = config.max_transfer_sz;

    esp_err_t err = spi_bus_initialize(config.host, &buscfg, config.dma_chan);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to initialize SPI host %d", config.host);

    host_ = config.host;
    initialized_ = true;
    return ESP_OK;
}

/**
 * @brief Deinitialize and free the physical SPI bus.
 */
esp_err_t SpiBus::Deinitialize() {
    if (!initialized_) {
        return ESP_OK;
    }

    esp_err_t err = spi_bus_free(host_);
    if (err == ESP_OK) {
        initialized_ = false;
    } else {
        ESP_LOGE(TAG, "Failed to free SPI host %d: %s", host_, esp_err_to_name(err));
    }
    return err;
}

/**
 * @brief Return the ESP-IDF SPI host identifier managed by this bus.
 */
spi_host_device_t SpiBus::GetHost() const { return host_; }

/**
 * @brief Check whether the SPI bus has been initialized.
 */
bool SpiBus::IsInitialized() const { return initialized_; }

/**
 * @brief Construct and attach the slave device to an SPI bus using SpiDeviceConfig.
 */
SpiDevice::SpiDevice(const SpiDeviceConfig& config) { ESP_ERROR_CHECK(Attach(config)); }

/**
 * @brief Construct and attach the slave device to an SPI bus with explicit parameters.
 */
SpiDevice::SpiDevice(spi_host_device_t host, gpio_num_t cs_pin, int clock_speed_hz, uint8_t mode) {
    SpiDeviceConfig config = {};
    config.host = host;
    config.cs_pin = cs_pin;
    config.clock_speed_hz = clock_speed_hz;
    config.mode = mode;
    config.cs_ena_pretrans = 1;
    config.cs_ena_posttrans = 1;
    config.queue_size = 4;
    ESP_ERROR_CHECK(Attach(config));
}

/**
 * @brief Virtual destructor that removes the slave device from the SPI bus.
 */
SpiDevice::~SpiDevice() { Detach(); }

/**
 * @brief Attach this slave device to the SPI bus.
 */
esp_err_t SpiDevice::Attach(const SpiDeviceConfig& config) {
    if (spi_handle_ != nullptr) {
        ESP_LOGW(TAG, "SPI device already attached on host %d", host_);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Attach SPI device on host %d (CS=%d, clk=%d Hz, mode=%u)", config.host,
             config.cs_pin, config.clock_speed_hz, config.mode);

    spi_device_interface_config_t devcfg = {};
    devcfg.command_bits = 0;
    devcfg.address_bits = 0;
    devcfg.dummy_bits = 0;
    devcfg.mode = config.mode;
    devcfg.clock_speed_hz = config.clock_speed_hz;
    devcfg.spics_io_num = config.cs_pin;
    devcfg.cs_ena_pretrans = config.cs_ena_pretrans;
    devcfg.cs_ena_posttrans = config.cs_ena_posttrans;
    devcfg.queue_size = config.queue_size;

    esp_err_t err = spi_bus_add_device(config.host, &devcfg, &spi_handle_);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to add SPI device on host %d", config.host);

    host_ = config.host;
    return ESP_OK;
}

/**
 * @brief Detach this slave device from the SPI bus.
 */
esp_err_t SpiDevice::Detach() {
    if (spi_handle_ == nullptr) {
        return ESP_OK;
    }

    esp_err_t err = spi_bus_remove_device(spi_handle_);
    if (err == ESP_OK) {
        spi_handle_ = nullptr;
    } else {
        ESP_LOGE(TAG, "Failed to remove SPI device on host %d: %s", host_, esp_err_to_name(err));
    }
    return err;
}

/**
 * @brief Perform a full-duplex SPI transfer of arbitrary byte length.
 */
esp_err_t SpiDevice::Transfer(const uint8_t* tx_data, uint8_t* rx_data, size_t length) {
    ESP_RETURN_ON_FALSE(spi_handle_ != nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "SPI device not attached");
    ESP_RETURN_ON_FALSE(length > 0, ESP_ERR_INVALID_ARG, TAG, "Transfer length must be > 0");
    ESP_RETURN_ON_FALSE(tx_data != nullptr || rx_data != nullptr, ESP_ERR_INVALID_ARG, TAG,
                        "Both tx_data and rx_data are null");

    spi_transaction_t trans = {};
    trans.length = length * 8;

    if (length <= 4) {
        if (tx_data != nullptr) {
            trans.flags |= SPI_TRANS_USE_TXDATA;
            memcpy(trans.tx_data, tx_data, length);
        }
        if (rx_data != nullptr) {
            trans.flags |= SPI_TRANS_USE_RXDATA;
        }

        esp_err_t err = spi_device_transmit(spi_handle_, &trans);
        if (err == ESP_OK && rx_data != nullptr) {
            memcpy(rx_data, trans.rx_data, length);
        }
        return err;
    }

    trans.tx_buffer = tx_data;
    trans.rx_buffer = rx_data;
    return spi_device_transmit(spi_handle_, &trans);
}

/**
 * @brief Write a buffer of bytes to the SPI slave device (ignoring MISO).
 */
esp_err_t SpiDevice::Write(const uint8_t* tx_data, size_t length) {
    ESP_RETURN_ON_FALSE(tx_data != nullptr, ESP_ERR_INVALID_ARG, TAG, "tx_data is null");
    return Transfer(tx_data, nullptr, length);
}

/**
 * @brief Read a buffer of bytes from the SPI slave device (sending 0x00 on MOSI).
 */
esp_err_t SpiDevice::Read(uint8_t* rx_data, size_t length) {
    ESP_RETURN_ON_FALSE(rx_data != nullptr, ESP_ERR_INVALID_ARG, TAG, "rx_data is null");
    return Transfer(nullptr, rx_data, length);
}

/**
 * @brief Transmit a 16-bit (2-byte) frame to the SPI slave device within one CS assertion.
 */
esp_err_t SpiDevice::WriteFrame16(uint8_t byte0, uint8_t byte1) {
    ESP_RETURN_ON_FALSE(spi_handle_ != nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "SPI device not attached");

    spi_transaction_t trans = {};
    trans.flags = SPI_TRANS_USE_TXDATA;
    trans.length = 16;
    trans.tx_data[0] = byte0;
    trans.tx_data[1] = byte1;

    return spi_device_transmit(spi_handle_, &trans);
}

/**
 * @brief Perform a full-duplex 16-bit (2-byte) frame transfer within one CS assertion.
 */
esp_err_t SpiDevice::TransferFrame16(uint8_t tx_byte0, uint8_t tx_byte1, uint8_t* rx_byte0,
                                     uint8_t* rx_byte1) {
    ESP_RETURN_ON_FALSE(spi_handle_ != nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "SPI device not attached");

    spi_transaction_t trans = {};
    trans.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    trans.length = 16;
    trans.tx_data[0] = tx_byte0;
    trans.tx_data[1] = tx_byte1;

    esp_err_t err = spi_device_transmit(spi_handle_, &trans);
    if (err == ESP_OK) {
        if (rx_byte0 != nullptr) {
            *rx_byte0 = trans.rx_data[0];
        }
        if (rx_byte1 != nullptr) {
            *rx_byte1 = trans.rx_data[1];
        }
    }
    return err;
}

/**
 * @brief Construct and attach the LCD panel IO to an SPI bus using SpiLcdDeviceConfig.
 */
SpiLcdDevice::SpiLcdDevice(const SpiLcdDeviceConfig& config) {
    ESP_ERROR_CHECK(AttachPanelIo(config));
}

/**
 * @brief Virtual destructor that deletes the LCD panel IO handle.
 */
SpiLcdDevice::~SpiLcdDevice() { DetachPanelIo(); }

/**
 * @brief Attach and create the ESP-IDF LCD SPI panel IO handle on the SPI bus.
 */
esp_err_t SpiLcdDevice::AttachPanelIo(const SpiLcdDeviceConfig& config) {
    if (panel_io_ != nullptr) {
        ESP_LOGW(TAG, "LCD panel IO already attached on host %d", host_);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "Attach LCD panel IO on host %d (CS=%d, DC=%d, clk=%d Hz, mode=%u)", config.host,
             config.cs_pin, config.dc_pin, config.clock_speed_hz, config.mode);

    // Keep internal pull-ups enabled on CS and DC so DC never floats when esp_lcd_panel_io_spi
    // disables DC output between transactions in its post-transaction ISR callback.
    if (config.cs_pin != GPIO_NUM_NC) {
        gpio_pullup_en(config.cs_pin);
    }
    if (config.dc_pin != GPIO_NUM_NC) {
        gpio_pullup_en(config.dc_pin);
    }

    esp_lcd_panel_io_spi_config_t io_config = {};
    io_config.cs_gpio_num = config.cs_pin;
    io_config.dc_gpio_num = config.dc_pin;
    io_config.spi_mode = config.mode;
    io_config.pclk_hz = config.clock_speed_hz;
    io_config.trans_queue_depth = config.trans_queue_depth;
    io_config.lcd_cmd_bits = config.lcd_cmd_bits;
    io_config.lcd_param_bits = config.lcd_param_bits;
    io_config.cs_ena_pretrans = 2;
    io_config.cs_ena_posttrans = 2;

    esp_err_t err = esp_lcd_new_panel_io_spi(config.host, &io_config, &panel_io_);
    ESP_RETURN_ON_ERROR(err, TAG, "Failed to create LCD panel IO on host %d", config.host);

    host_ = config.host;
    return ESP_OK;
}

/**
 * @brief Detach and delete the ESP-IDF LCD SPI panel IO handle.
 */
esp_err_t SpiLcdDevice::DetachPanelIo() {
    if (panel_io_ == nullptr) {
        return ESP_OK;
    }

    esp_err_t err = esp_lcd_panel_io_del(panel_io_);
    if (err == ESP_OK) {
        panel_io_ = nullptr;
    } else {
        ESP_LOGE(TAG, "Failed to delete LCD panel IO on host %d: %s", host_, esp_err_to_name(err));
    }
    return err;
}

/**
 * @brief Return the underlying esp_lcd_panel_io_handle_t.
 */
esp_lcd_panel_io_handle_t SpiLcdDevice::GetPanelIo() const { return panel_io_; }
