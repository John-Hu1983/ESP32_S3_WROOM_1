#ifndef _ST7796_LCD_H_
#define _ST7796_LCD_H_

#include "bus/spi/spi_bus.h"
#include "device/extender/gpba02b.h"
#include "display/lcd_display.h"

class St7796Lcd : protected SpiLcdDevice {
private:
    Gpba02b* extender_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    LcdDisplay* display_ = nullptr;

    /**
     * @brief Perform hardware reset on the LCD panel via GPBA02B PA5 (LCD_RESET).
     */
    void HardwareReset();

    /**
     * @brief Initialize the ST7365P/ST7796 LCD driver and create the SpiLcdDisplay instance.
     */
    void InitializeLcdDisplay();

public:
    /**
     * @brief Construct the St7796Lcd device and attach to the shared SPI bus.
     */
    explicit St7796Lcd(Gpba02b* extender = nullptr);

    /**
     * @brief Destroy the St7796Lcd device.
     */
    ~St7796Lcd() override = default;

    /**
     * @brief Get the underlying LcdDisplay pointer.
     */
    LcdDisplay* GetDisplay() const;
};

#endif  // _ST7796_LCD_H_
