#ifndef _ST7796_LCD_H_
#define _ST7796_LCD_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"

#include <esp_lcd_types.h>
#include <lvgl.h>

class St7796Lcd : protected SpiLcdDevice {
private:
    Gpba02b* extender_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    lv_display_t* lvgl_display_ = nullptr;

    /*
    brief : Reset the LCD through GPBA02B PA5 (LCD_RESET), if the extender is present.
    argu in: None.
    argu out: None.
    */
    void HardwareReset();

    /*
    brief : Start the panel and register its LVGL display. The custom init sequence sets
            COLMOD to RGB565 without overwriting the ST7365P factory OTP settings.
    argu in: None.
    argu out: None.
    */
    void InitializeLcdDisplay();

public:
    /*
    brief : Attach the panel to the shared SPI bus and initialize the display.
    argu in: extender - optional GPIO extender used for hardware reset.
    argu out: None.
    */
    explicit St7796Lcd(Gpba02b* extender = nullptr);

    /*
    brief : Destroy the LCD wrapper and release the base SPI panel I/O handle.
    argu in: None.
    argu out: None.
    */
    ~St7796Lcd() override = default;

    /*
    brief : Access the registered LVGL display.
    argu in: None.
    argu out: Non-owning display pointer, or nullptr if registration failed.
    */
    lv_display_t* GetLvglDisplay() const;
};

#endif  // _ST7796_LCD_H_
