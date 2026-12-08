#ifndef _BSP_H_
#define _BSP_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"
#include "device/lcd/st7796/st7796_lcd.h"
#include "png/png_decoder.h"

/**
 * @brief Board Support Package (BSP) manager for the JohnGao board, responsible for
 *        initializing shared buses (SPI2/SPI3), on-board peripheral devices, and Desktop UI.
 */
class Bsp {
private:
    bool initialized_ = false;
    SpiBus spi2_bus_;
    SpiBus spi3_bus_;
    Gpba02b* extender_ = nullptr;
    St7796Lcd* lcd_ = nullptr;

    /**
     * @brief Initialize the shared SPI2 and SPI3 buses.
     */
    void InitializeSpiBuses();

    /**
     * @brief Initialize board peripheral devices mounted on the SPI buses.
     */
    void InitializeDevices();

    /**
     * @brief Private constructor to enforce a single board-wide Bsp instance.
     */
    Bsp() = default;

    /**
     * @brief Destroy the Bsp instance.
     */
    ~Bsp() = default;

public:
    Bsp(const Bsp&) = delete;
    Bsp& operator=(const Bsp&) = delete;

    /**
     * @brief Return the global singleton Bsp instance.
     */
    static Bsp& GetInstance();

    /**
     * @brief Initialize all board buses and peripheral devices.
     */
    void Initialize();

    /**
     * @brief Return the GPBA02B I/O extender instance.
     */
    Gpba02b* GetExtender() const;

    /**
     * @brief Return the ST7796 LCD wrapper instance.
     */
    St7796Lcd* GetLcd() const;

    /**
     * @brief Return the PNG asset decoder driver instance.
     */
    PngDecoder* GetPngDecoder() const;
};

#endif  // _BSP_H_
