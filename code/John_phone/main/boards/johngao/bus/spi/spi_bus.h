#ifndef JOHNGAO_SPI_BUS_H_
#define JOHNGAO_SPI_BUS_H_

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_err.h>
#include <esp_lcd_panel_io.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    spi_host_device_t host;
    gpio_num_t sclk_pin;
    gpio_num_t mosi_pin;
    gpio_num_t miso_pin;
    int max_transfer_sz;
    spi_dma_chan_t dma_chan;
} SpiBusConfig;

typedef struct {
    spi_host_device_t host;
    gpio_num_t cs_pin;
    int clock_speed_hz;
    uint8_t mode;
    uint16_t cs_ena_pretrans;
    uint8_t cs_ena_posttrans;
    int queue_size;
} SpiDeviceConfig;

typedef struct {
    spi_host_device_t host;
    gpio_num_t cs_pin;
    gpio_num_t dc_pin;
    int clock_speed_hz;
    uint8_t mode;
    size_t trans_queue_depth;
    int lcd_cmd_bits;
    int lcd_param_bits;
} SpiLcdDeviceConfig;

/* Zero-initialize each owner before use. Do not copy a live owner or its handle. */
typedef struct {
    spi_host_device_t host;
    bool initialized;
} SpiBus;

typedef struct {
    spi_host_device_t host;
    spi_device_handle_t handle;
} SpiDevice;

typedef struct {
    spi_host_device_t host;
    esp_lcd_panel_io_handle_t panel_io;
} SpiLcdDevice;

/* Reserve and configure the physical SPI host if not already initialized. */
esp_err_t spi_init_bus(SpiBus* bus, const SpiBusConfig* config);

/* Release the SPI host once all of its devices have been detached. */
esp_err_t spi_deinit_bus(SpiBus* bus);

/* Attach the slave to an initialized SPI bus if not already attached. */
esp_err_t spi_attach_device(SpiDevice* device, const SpiDeviceConfig* config);

/* Remove the slave and release its ESP-IDF handle. */
esp_err_t spi_detach_device(SpiDevice* device);

/*
 * Transfer length bytes. At least one of tx_data and rx_data must be non-NULL.
 * Any supplied buffer must have room for length bytes.
 */
esp_err_t spi_transfer_data(SpiDevice* device, const uint8_t* tx_data, uint8_t* rx_data, size_t length);

/* Send a two-byte frame under a single chip-select assertion. */
esp_err_t spi_write_frame16(SpiDevice* device, uint8_t byte0, uint8_t byte1);

/* Exchange two bytes under a single chip-select assertion; either output may be NULL. */
esp_err_t spi_transfer_frame16(SpiDevice* device, uint8_t tx_byte0, uint8_t tx_byte1, uint8_t* rx_byte0, uint8_t* rx_byte1);

/*
 * Attach panel I/O and enable CS/DC pull-ups so DC cannot float between transactions
 * when the ESP-IDF driver disables its output.
 */
esp_err_t spi_attach_panel_io(SpiLcdDevice* device, const SpiLcdDeviceConfig* config);

/* Delete the ESP-IDF panel I/O handle after the panel has been released. */
esp_err_t spi_detach_panel_io(SpiLcdDevice* device);

#endif
