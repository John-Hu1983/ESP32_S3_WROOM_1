#ifndef _SPI_BUS_H_
#define _SPI_BUS_H_

#include <driver/gpio.h>
#include <driver/spi_common.h>
#include <driver/spi_master.h>
#include <esp_err.h>
#include <esp_lcd_panel_io.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Configuration structure for initializing a physical SPI bus.
 */
struct SpiBusConfig {
    spi_host_device_t host = SPI3_HOST;
    gpio_num_t sclk_pin = GPIO_NUM_NC;
    gpio_num_t mosi_pin = GPIO_NUM_NC;
    gpio_num_t miso_pin = GPIO_NUM_NC;
    int max_transfer_sz = 4096;
    spi_dma_chan_t dma_chan = SPI_DMA_CH_AUTO;
};

/**
 * @brief Configuration structure for attaching a slave device to an SPI bus.
 */
struct SpiDeviceConfig {
    spi_host_device_t host = SPI3_HOST;
    gpio_num_t cs_pin = GPIO_NUM_NC;
    int clock_speed_hz = 1 * 1000 * 1000;
    uint8_t mode = 0;
    uint16_t cs_ena_pretrans = 1;
    uint8_t cs_ena_posttrans = 1;
    int queue_size = 4;
};

/**
 * @brief Configuration structure for attaching an LCD panel IO device to an SPI bus.
 */
struct SpiLcdDeviceConfig {
    spi_host_device_t host = SPI2_HOST;
    gpio_num_t cs_pin = GPIO_NUM_NC;
    gpio_num_t dc_pin = GPIO_NUM_NC;
    int clock_speed_hz = 40 * 1000 * 1000;
    uint8_t mode = 0;
    size_t trans_queue_depth = 10;
    int lcd_cmd_bits = 8;
    int lcd_param_bits = 8;
};

/**
 * @brief SPI bus manager responsible for creating and destroying a shared physical SPI bus.
 */
class SpiBus {
private:
    spi_host_device_t host_ = SPI3_HOST;
    bool initialized_ = false;

public:
    /**
     * @brief Construct an uninitialized SpiBus object.
     */
    SpiBus() = default;

    /**
     * @brief Construct and immediately initialize the physical SPI bus.
     */
    explicit SpiBus(const SpiBusConfig& config);

    /**
     * @brief Construct and immediately initialize the physical SPI bus with pin parameters.
     */
    SpiBus(spi_host_device_t host, gpio_num_t sclk_pin, gpio_num_t mosi_pin, gpio_num_t miso_pin,
           int max_transfer_sz = 4096);

    /**
     * @brief Destroy the SpiBus object and free the underlying ESP-IDF SPI bus resources.
     */
    ~SpiBus();

    SpiBus(const SpiBus&) = delete;
    SpiBus& operator=(const SpiBus&) = delete;

    /**
     * @brief Initialize the physical SPI bus with the specified configuration.
     */
    esp_err_t Initialize(const SpiBusConfig& config);

    /**
     * @brief Deinitialize and free the physical SPI bus.
     */
    esp_err_t Deinitialize();

    /**
     * @brief Return the ESP-IDF SPI host identifier managed by this bus.
     */
    spi_host_device_t GetHost() const;

    /**
     * @brief Check whether the SPI bus has been initialized.
     */
    bool IsInitialized() const;
};

/**
 * @brief Base SPI slave device class encapsulating CS control, clock rate, and Read/Write/Transfer
 *        operations on a shared SPI bus.
 */
class SpiDevice {
protected:
    spi_host_device_t host_ = SPI3_HOST;
    spi_device_handle_t spi_handle_ = nullptr;

public:
    /**
     * @brief Construct an unattached SpiDevice instance.
     */
    SpiDevice() = default;

    /**
     * @brief Construct and attach the slave device to an SPI bus using SpiDeviceConfig.
     */
    explicit SpiDevice(const SpiDeviceConfig& config);

    /**
     * @brief Construct and attach the slave device to an SPI bus with explicit parameters.
     */
    SpiDevice(spi_host_device_t host, gpio_num_t cs_pin, int clock_speed_hz, uint8_t mode = 0);

    /**
     * @brief Virtual destructor that removes the slave device from the SPI bus.
     */
    virtual ~SpiDevice();

    SpiDevice(const SpiDevice&) = delete;
    SpiDevice& operator=(const SpiDevice&) = delete;

    /**
     * @brief Attach this slave device to the SPI bus.
     */
    esp_err_t Attach(const SpiDeviceConfig& config);

    /**
     * @brief Detach this slave device from the SPI bus.
     */
    esp_err_t Detach();

    /**
     * @brief Perform a full-duplex SPI transfer of arbitrary byte length.
     */
    esp_err_t Transfer(const uint8_t* tx_data, uint8_t* rx_data, size_t length);

    /**
     * @brief Write a buffer of bytes to the SPI slave device (ignoring MISO).
     */
    esp_err_t Write(const uint8_t* tx_data, size_t length);

    /**
     * @brief Read a buffer of bytes from the SPI slave device (sending 0x00 on MOSI).
     */
    esp_err_t Read(uint8_t* rx_data, size_t length);

    /**
     * @brief Transmit a 16-bit (2-byte) frame to the SPI slave device within one CS assertion.
     */
    esp_err_t WriteFrame16(uint8_t byte0, uint8_t byte1);

    /**
     * @brief Perform a full-duplex 16-bit (2-byte) frame transfer within one CS assertion.
     */
    esp_err_t TransferFrame16(uint8_t tx_byte0, uint8_t tx_byte1, uint8_t* rx_byte0,
                              uint8_t* rx_byte1);
};

/**
 * @brief Base SPI LCD panel IO device class encapsulating esp_lcd_panel_io_handle_t creation
 *        and destruction on a shared SPI bus.
 */
class SpiLcdDevice {
protected:
    spi_host_device_t host_ = SPI2_HOST;
    esp_lcd_panel_io_handle_t panel_io_ = nullptr;

public:
    /**
     * @brief Construct an unattached SpiLcdDevice instance.
     */
    SpiLcdDevice() = default;

    /**
     * @brief Construct and attach the LCD panel IO to an SPI bus using SpiLcdDeviceConfig.
     */
    explicit SpiLcdDevice(const SpiLcdDeviceConfig& config);

    /**
     * @brief Virtual destructor that deletes the LCD panel IO handle.
     */
    virtual ~SpiLcdDevice();

    SpiLcdDevice(const SpiLcdDevice&) = delete;
    SpiLcdDevice& operator=(const SpiLcdDevice&) = delete;

    /**
     * @brief Attach and create the ESP-IDF LCD SPI panel IO handle on the SPI bus.
     */
    esp_err_t AttachPanelIo(const SpiLcdDeviceConfig& config);

    /**
     * @brief Detach and delete the ESP-IDF LCD SPI panel IO handle.
     */
    esp_err_t DetachPanelIo();

    /**
     * @brief Return the underlying esp_lcd_panel_io_handle_t.
     */
    esp_lcd_panel_io_handle_t GetPanelIo() const;
};

#endif  // _SPI_BUS_H_
