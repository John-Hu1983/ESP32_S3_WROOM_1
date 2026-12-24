#ifndef JOHNGAO_BSP_H_
#define JOHNGAO_BSP_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"
#include "device/keyboard/keyboard.h"
#include "device/lcd/ST7796/st7796_lcd.h"

/* The board owns these devices for the lifetime of the firmware. */
typedef struct {
    bool initialized;
    SpiBus spi2;
    SpiBus spi3;
    Gpba02b extender;
    St7796Lcd lcd;
    Gpba02bButtons buttons;
} Bsp;

#ifdef __cplusplus
extern "C" {
#endif

/* Start the signal bus, serial buses, peripherals and UI once during board startup. */
void bsp_init_board(void);

/* Borrow the board's extender, or NULL before attachment. */
Gpba02b* bsp_get_extender(void);

/* Borrow the board's LCD, or NULL before registration. */
St7796Lcd* bsp_get_lcd(void);

#ifdef __cplusplus
}
#endif

/*
 * Internal helpers in the implementation:
 * _bsp_init_serial_buses initializes SPI2 and SPI3.
 * _bsp_init_devices powers the peripherals, then starts the LCD, desktop and buttons.
 */

#endif
