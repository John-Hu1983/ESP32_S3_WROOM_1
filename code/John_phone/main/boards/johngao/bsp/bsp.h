#ifndef _BSP_H_
#define _BSP_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"
#include "device/keyboard/keyboard.h"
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
    Gpba02bButtons buttons_;

    /*
    brief : Initialize the board's serial buses, currently SPI2 and SPI3.
    argu in: None.
    argu out: None.
    */
    void InitializeSerialBus();

    /*
    brief : Initialize the extender, power and PWM, LCD, and desktop, then start the buttons.
    argu in: None.
    argu out: None.
    */
    void InitializeDevices();

    /*
    brief : Create the singleton with its buses and peripherals uninitialized.
    argu in: None.
    argu out: None.
    */
    Bsp() = default;

    /*
    brief : Destroy the singleton and release its SPI bus members.
    argu in: None.
    argu out: None.
    */
    ~Bsp() = default;

public:
    /*
    brief : Prevent creation of a second BSP by copying the singleton.
    argu in: Source BSP.
    argu out: None; this constructor is deleted.
    */
    Bsp(const Bsp&) = delete;

    /*
    brief : Prevent replacement of the singleton by copy assignment.
    argu in: Source BSP.
    argu out: None; this operator is deleted.
    */
    Bsp& operator=(const Bsp&) = delete;

    /*
    brief : Access the board-wide BSP.
    argu in: None.
    argu out: Reference to the singleton.
    */
    static Bsp& GetInstance();

    /*
    brief : Start the signal bus and initialize the board buses and peripherals once.
    argu in: None.
    argu out: None.
    */
    void Initialize();

    /*
    brief : Access the GPBA02B I/O extender.
    argu in: None.
    argu out: Non-owning pointer to the extender, or nullptr before initialization.
    */
    Gpba02b* GetExtender() const;

    /*
    brief : Access the ST7796 LCD driver.
    argu in: None.
    argu out: Non-owning pointer to the LCD driver, or nullptr before initialization.
    */
    St7796Lcd* GetLcd() const;

    /*
    brief : Access the PNG asset decoder.
    argu in: None.
    argu out: Non-owning pointer to the decoder singleton.
    */
    PngDecoder* GetPngDecoder() const;
};

#endif  // _BSP_H_
