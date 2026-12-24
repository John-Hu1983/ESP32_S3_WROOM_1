#ifndef JOHNGAO_ST7796_LCD_H_
#define JOHNGAO_ST7796_LCD_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"

#include <esp_lcd_types.h>
#include <lvgl.h>

typedef struct St7796Lcd {
    SpiLcdDevice spi;
    esp_lcd_panel_handle_t panel;
    lv_display_t* display;
} St7796Lcd;

/*
 * Attach a zero-initialized LCD, reset it via the optional extender, and start
 * LVGL. Call once during board startup. An initialization failure is fatal.
 */
void st7796_init_lcd(St7796Lcd* self, Gpba02b* extender);

/* Borrow the LVGL display, or NULL before registration. */
lv_display_t* st7796_get_display(const St7796Lcd* self);

/*
 * Internal helpers in the implementation:
 * _st7796_reset_hardware pulses LCD_RESET on GPBA02B PA5.
 * _st7796_init_display sets RGB565 without overwriting the ST7365P factory OTP.
 */

#endif
