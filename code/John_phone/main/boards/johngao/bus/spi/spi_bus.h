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
    /*
    brief : Create an SPI bus wrapper without reserving the host.
    argu in: None.
    argu out: None.
    */
    SpiBus() = default;

    /*
    brief : Create and initialize the physical SPI bus.
    argu in: config - bus host, signals, transfer limit, and DMA channel.
    argu out: None.
    */
    explicit SpiBus(const SpiBusConfig& config);

    /*
    brief : Create and initialize an SPI bus with automatic DMA channel selection.
    argu in: host - SPI controller; sclk_pin, mosi_pin, miso_pin - signal GPIOs;
             max_transfer_sz - maximum transfer size in bytes.
    argu out: None.
    */
    SpiBus(spi_host_device_t host, gpio_num_t sclk_pin, gpio_num_t mosi_pin, gpio_num_t miso_pin,
           int max_transfer_sz = 4096);

    /*
    brief : Destroy the wrapper and release the physical SPI bus.
    argu in: None.
    argu out: None.
    */
    ~SpiBus();

    /*
    brief : Prevent copying ownership of an SPI bus.
    argu in: Source bus.
    argu out: None; this constructor is deleted.
    */
    SpiBus(const SpiBus&) = delete;

    /*
    brief : Prevent replacing an SPI bus by copy assignment.
    argu in: Source bus.
    argu out: None; this operator is deleted.
    */
    SpiBus& operator=(const SpiBus&) = delete;

    /*
    brief : Reserve and configure the physical SPI host if not already initialized.
    argu in: config - bus host, signals, transfer limit, and DMA channel.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Initialize(const SpiBusConfig& config);

    /*
    brief : Release the SPI bus after its devices have been detached.
    argu in: None.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Deinitialize();

    /*
    brief : Identify the SPI controller tracked by this wrapper.
    argu in: None.
    argu out: ESP-IDF SPI host identifier.
    */
    spi_host_device_t GetHost() const;

    /*
    brief : Check whether the wrapper owns an initialized SPI bus.
    argu in: None.
    argu out: true if initialized; false otherwise.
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
    /*
    brief : Create a device wrapper without attaching it to a bus.
    argu in: None.
    argu out: None.
    */
    SpiDevice() = default;

    /*
    brief : Create and attach an SPI device.
    argu in: config - bus host, chip select, clock, mode, and transaction settings.
    argu out: None.
    */
    explicit SpiDevice(const SpiDeviceConfig& config);

    /*
    brief : Attach a device using default chip-select timing and queue size.
    argu in: host - SPI controller; cs_pin - chip-select GPIO;
             clock_speed_hz - SPI clock rate in hertz; mode - SPI mode (0-3).
    argu out: None.
    */
    SpiDevice(spi_host_device_t host, gpio_num_t cs_pin, int clock_speed_hz, uint8_t mode = 0);

    /*
    brief : Destroy the wrapper and detach the device from the bus.
    argu in: None.
    argu out: None.
    */
    virtual ~SpiDevice();

    /*
    brief : Prevent copying ownership of an attached SPI device.
    argu in: Source device.
    argu out: None; this constructor is deleted.
    */
    SpiDevice(const SpiDevice&) = delete;

    /*
    brief : Prevent replacing an SPI device by copy assignment.
    argu in: Source device.
    argu out: None; this operator is deleted.
    */
    SpiDevice& operator=(const SpiDevice&) = delete;

    /*
    brief : Attach the device to an initialized SPI bus if not already attached.
    argu in: config - bus host, chip select, clock, mode, and transaction settings.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Attach(const SpiDeviceConfig& config);

    /*
    brief : Remove the device from the SPI bus and release its handle.
    argu in: None.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Detach();

    /*
    brief : Transfer one frame over SPI; at least one of tx_data and rx_data is required.
    argu in: tx_data - bytes to send, or nullptr to omit transmission;
             length - number of bytes to transfer.
    argu out: rx_data - buffer for received bytes, or nullptr to discard them.
              Returns ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Transfer(const uint8_t* tx_data, uint8_t* rx_data, size_t length);

    /*
    brief : Send SPI data without keeping the response.
    argu in: tx_data - bytes to send; length - number of bytes.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Write(const uint8_t* tx_data, size_t length);

    /*
    brief : Receive SPI data without a caller-supplied transmit buffer.
    argu in: length - number of bytes to receive.
    argu out: rx_data - buffer with room for length bytes.
              Returns ESP_OK or an ESP-IDF error code.
    */
    esp_err_t Read(uint8_t* rx_data, size_t length);

    /*
    brief : Transmit a two-byte frame under one chip-select assertion.
    argu in: byte0, byte1 - bytes in transmit order.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t WriteFrame16(uint8_t byte0, uint8_t byte1);

    /*
    brief : Exchange a two-byte frame under one chip-select assertion.
    argu in: tx_byte0, tx_byte1 - bytes in transmit order.
    argu out: rx_byte0, rx_byte1 - received bytes; either may be nullptr.
              Returns ESP_OK or an ESP-IDF error code.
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
    /*
    brief : Create an LCD I/O wrapper without allocating a panel handle.
    argu in: None.
    argu out: None.
    */
    SpiLcdDevice() = default;

    /*
    brief : Create and attach the LCD panel I/O to an initialized SPI bus.
    argu in: config - bus host, pin, clock, queue, and LCD command settings.
    argu out: None.
    */
    explicit SpiLcdDevice(const SpiLcdDeviceConfig& config);

    /*
    brief : Destroy the LCD I/O wrapper and release its panel handle.
    argu in: None.
    argu out: None.
    */
    virtual ~SpiLcdDevice();

    /*
    brief : Prevent copying ownership of the LCD panel I/O handle.
    argu in: Source LCD device.
    argu out: None; this constructor is deleted.
    */
    SpiLcdDevice(const SpiLcdDevice&) = delete;

    /*
    brief : Prevent replacing an LCD device by copy assignment.
    argu in: Source LCD device.
    argu out: None; this operator is deleted.
    */
    SpiLcdDevice& operator=(const SpiLcdDevice&) = delete;

    /*
    brief : Attach the panel I/O and enable CS/DC pull-ups so DC cannot float between
            transactions when the ESP-IDF driver disables its output.
    argu in: config - bus host, pin, clock, queue, and LCD command settings.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t AttachPanelIo(const SpiLcdDeviceConfig& config);

    /*
    brief : Detach the LCD panel I/O and delete its ESP-IDF handle.
    argu in: None.
    argu out: ESP_OK or an ESP-IDF error code.
    */
    esp_err_t DetachPanelIo();

    /*
    brief : Access the underlying ESP-IDF panel I/O.
    argu in: None.
    argu out: Borrowed panel I/O handle, or nullptr if detached.
    */
    esp_lcd_panel_io_handle_t GetPanelIo() const;
};

#endif  // _SPI_BUS_H_
