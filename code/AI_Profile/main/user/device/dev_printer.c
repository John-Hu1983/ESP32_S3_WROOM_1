#include "dev_printer.h"

#define TAG "dev_printer"

static printer_ctx_t s_printer = {
    .initialized = false,
    .uart_port = UART_NUM_MAX,
    .tx_io_num = GPIO_NUM_NC,
    .rx_io_num = GPIO_NUM_NC,
    .rts_io_num = GPIO_NUM_NC,
    .cts_io_num = GPIO_NUM_NC,
    .write_timeout_ms = PRINTER_WRITE_TIMEOUT_MS_DEFAULT,
    .lock_timeout_ms = PRINTER_LOCK_TIMEOUT_MS_DEFAULT,
    .lock = NULL,
};

/*
 * brief : _printer_uart_pin_num.
 * input : see parameters.
 * output: return value from this function.
 * type  : private
 * theory: translate optional GPIO to UART pin number, or return no-change sentinel.
 */
static int _printer_uart_pin_num(gpio_num_t io_num) {
    if (bsp_common_gpio_is_valid(io_num)) {
        return (int)io_num;
    }
    return UART_PIN_NO_CHANGE;
}

/*
 * brief : _printer_release_io.
 * input : none.
 * output: none.
 * type  : private
 * theory: release all currently bound UART-related pins back to default GPIO state.
 */
static void _printer_release_io(void) {
    if (bsp_common_gpio_is_valid(s_printer.tx_io_num)) {
        (void)gpio_reset_pin(s_printer.tx_io_num);
    }
    if (bsp_common_gpio_is_valid(s_printer.rx_io_num)) {
        (void)gpio_reset_pin(s_printer.rx_io_num);
    }
    if (bsp_common_gpio_is_valid(s_printer.rts_io_num)) {
        (void)gpio_reset_pin(s_printer.rts_io_num);
    }
    if (bsp_common_gpio_is_valid(s_printer.cts_io_num)) {
        (void)gpio_reset_pin(s_printer.cts_io_num);
    }
}

/*
 * brief : _printer_release_io_from_config.
 * input : see parameters.
 * output: none.
 * type  : private
 * theory: rollback configured pins on partial init failure to avoid stale pin mux setup.
 */
static void _printer_release_io_from_config(const printer_cfg_t* cfg) {
    if (cfg == NULL) {
        return;
    }

    if (bsp_common_gpio_is_valid(cfg->tx_io_num)) {
        (void)gpio_reset_pin(cfg->tx_io_num);
    }
    if (bsp_common_gpio_is_valid(cfg->rx_io_num)) {
        (void)gpio_reset_pin(cfg->rx_io_num);
    }
    if (bsp_common_gpio_is_valid(cfg->rts_io_num)) {
        (void)gpio_reset_pin(cfg->rts_io_num);
    }
    if (bsp_common_gpio_is_valid(cfg->cts_io_num)) {
        (void)gpio_reset_pin(cfg->cts_io_num);
    }
}

/*
 * brief : _printer_take_lock.
 * input : none.
 * output: return value from this function.
 * type  : private
 * theory: serialize all printer I/O operations with timeout to prevent concurrent UART use.
 */
static esp_err_t _printer_take_lock(void) {
    TickType_t wait_ticks = pdMS_TO_TICKS((TickType_t)s_printer.lock_timeout_ms);

    if (s_printer.lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (xSemaphoreTake(s_printer.lock, wait_ticks) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}

/*
 * brief : _printer_give_lock.
 * input : none.
 * output: none.
 * type  : private
 * theory: release mutual exclusion after one printer transaction sequence completes.
 */
static void _printer_give_lock(void) {
    if (s_printer.lock != NULL) {
        (void)xSemaphoreGive(s_printer.lock);
    }
}

/*
 * brief : _printer_write_block.
 * input : see parameters.
 * output: return value from this function.
 * type  : private
 * theory: use one blocking UART write primitive that verifies byte count and TX completion.
 */
static esp_err_t _printer_write_block(const uint8_t* data, size_t data_len) {
    int written = 0;
    TickType_t wait_ticks = pdMS_TO_TICKS((TickType_t)s_printer.write_timeout_ms);

    if (!s_printer.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if ((data == NULL) && (data_len > 0U)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (data_len == 0U) {
        return ESP_OK;
    }

    written = uart_write_bytes(s_printer.uart_port, (const char*)data, data_len);
    if ((written < 0) || ((size_t)written != data_len)) {
        return ESP_FAIL;
    }

    return uart_wait_tx_done(s_printer.uart_port, wait_ticks);
}

/*
 * brief : _printer_text_is_ascii.
 * input : see parameters.
 * output: return value from this function.
 * type  : private
 * theory: enforce printable ASCII payload to match printer command parser expectations.
 */
static bool _printer_text_is_ascii(const char* text) {
    const uint8_t* p = (const uint8_t*)text;

    if (text == NULL) {
        return false;
    }

    while (*p != '\0') {
        if ((*p == '\r') || (*p == '\n') || (*p == '\t')) {
            p++;
            continue;
        }
        if ((*p < 0x20U) || (*p > 0x7EU)) {
            return false;
        }
        p++;
    }

    return true;
}

/*
 * brief : _printer_wait_flow_ready.
 * input : none.
 * output: return value from this function.
 * type  : private
 * theory: optionally honor DTR hardware flow-control before sending the next UART chunk.
 */
static esp_err_t _printer_wait_flow_ready(void) {
#ifdef PRINTER_UART_DTR_GPIO
    if (bsp_common_gpio_is_valid(PRINTER_UART_DTR_GPIO)) {
        while (gpio_get_level(PRINTER_UART_DTR_GPIO) != 0) {
            delay_ms(10u);
        }
    }
#endif
    return ESP_OK;
}

/*
 * brief : _printer_write_chunk.
 * input : see parameters.
 * output: return value from this function.
 * type  : private
 * theory: split large payloads into bounded chunks to reduce UART burst pressure.
 */
static esp_err_t _printer_write_chunk(const uint8_t* data,
                                      size_t data_len,
                                      size_t chunk_bytes) {
    esp_err_t ret = ESP_OK;
    size_t offset = 0U;
    size_t chunk_len = 0U;

    if ((data == NULL) && (data_len > 0U)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (chunk_bytes == 0U) {
        return ESP_ERR_INVALID_ARG;
    }

    while (offset < data_len) {
        chunk_len = data_len - offset;
        if (chunk_len > chunk_bytes) {
            chunk_len = chunk_bytes;
        }

        (void)_printer_wait_flow_ready();
        ret = _printer_write_block(&data[offset], chunk_len);
        if (ret != ESP_OK) {
            return ret;
        }
        offset += chunk_len;
    }

    return ESP_OK;
}

/*
 * brief : printer_init.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: validate config then initialize UART driver and runtime context exactly once.
 */
esp_err_t printer_init(const printer_cfg_t* config) {
    esp_err_t ret = ESP_OK;
    printer_cfg_t default_cfg = { 0 };
    const printer_cfg_t* cfg = config;

    if (cfg == NULL) {
        default_cfg.uart_port = PRINTER_UART_HOST;
        default_cfg.baud_rate = PRINTER_UART_BAUDRATE;
        default_cfg.tx_io_num = PRINTER_UART_TX_GPIO;
        default_cfg.rx_io_num = PRINTER_UART_RX_GPIO;
        default_cfg.rts_io_num = GPIO_NUM_NC;
        default_cfg.cts_io_num = GPIO_NUM_NC;
        default_cfg.tx_buffer_size = PRINTER_UART_TX_BUFFER_SIZE_DEFAULT;
        default_cfg.rx_buffer_size = PRINTER_UART_RX_BUFFER_SIZE_DEFAULT;
        default_cfg.queue_size = PRINTER_UART_QUEUE_SIZE_DEFAULT;
        default_cfg.write_timeout_ms = PRINTER_WRITE_TIMEOUT_MS_DEFAULT;
        default_cfg.lock_timeout_ms = PRINTER_LOCK_TIMEOUT_MS_DEFAULT;
        cfg = &default_cfg;
    }

    if (s_printer.initialized) {
        return ESP_OK;
    }

    if ((cfg->uart_port < UART_NUM_0) || (cfg->uart_port >= UART_NUM_MAX)
        || (cfg->baud_rate <= 0) || !bsp_common_gpio_is_valid(cfg->tx_io_num)
        || (cfg->tx_buffer_size <= 0) || (cfg->rx_buffer_size < 0)
        || (cfg->queue_size < 0) || (cfg->write_timeout_ms == 0U)
        || (cfg->lock_timeout_ms == 0U)) {
        return ESP_ERR_INVALID_ARG;
    }

    ret = batvol_init_cfg();
    if (ret != ESP_OK) {
        return ret;
    }

    if (s_printer.lock == NULL) {
        s_printer.lock = xSemaphoreCreateMutex();
        if (s_printer.lock == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }

    uart_config_t uart_cfg = {
        .baud_rate = cfg->baud_rate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 0,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ret = uart_param_config(cfg->uart_port, &uart_cfg);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = uart_set_pin(cfg->uart_port,
                       _printer_uart_pin_num(cfg->tx_io_num),
                       _printer_uart_pin_num(cfg->rx_io_num),
                       _printer_uart_pin_num(cfg->rts_io_num),
                       _printer_uart_pin_num(cfg->cts_io_num));
    if (ret != ESP_OK) {
        _printer_release_io_from_config(cfg);
        return ret;
    }

    ret = uart_driver_install(cfg->uart_port,
                              cfg->rx_buffer_size,
                              cfg->tx_buffer_size,
                              cfg->queue_size,
                              NULL,
                              0);
    if (ret != ESP_OK) {
        _printer_release_io_from_config(cfg);
        return ret;
    }

    s_printer.uart_port = cfg->uart_port;
    s_printer.tx_io_num = cfg->tx_io_num;
    s_printer.rx_io_num = cfg->rx_io_num;
    s_printer.rts_io_num = cfg->rts_io_num;
    s_printer.cts_io_num = cfg->cts_io_num;
    s_printer.write_timeout_ms = cfg->write_timeout_ms;
    s_printer.lock_timeout_ms = cfg->lock_timeout_ms;
    s_printer.initialized = true;

    return ESP_OK;
}

/*
 * brief : printer_deinit.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: stop data path, delete driver, and reset runtime fields to known defaults.
 */
esp_err_t printer_deinit(void) {
    esp_err_t ret = ESP_OK;

    if (!s_printer.initialized) {
        return ESP_OK;
    }

    ret = _printer_take_lock();
    if (ret != ESP_OK) {
        return ret;
    }

    (void)uart_wait_tx_done(s_printer.uart_port,
                            pdMS_TO_TICKS((TickType_t)s_printer.write_timeout_ms));
    (void)uart_flush_input(s_printer.uart_port);

    ret = uart_driver_delete(s_printer.uart_port);

    _printer_release_io();

    s_printer.initialized = false;
    s_printer.uart_port = UART_NUM_MAX;
    s_printer.tx_io_num = GPIO_NUM_NC;
    s_printer.rx_io_num = GPIO_NUM_NC;
    s_printer.rts_io_num = GPIO_NUM_NC;
    s_printer.cts_io_num = GPIO_NUM_NC;
    s_printer.write_timeout_ms = PRINTER_WRITE_TIMEOUT_MS_DEFAULT;
    s_printer.lock_timeout_ms = PRINTER_LOCK_TIMEOUT_MS_DEFAULT;

    _printer_give_lock();
    return ret;
}

/*
 * brief : printer_is_ready.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: expose lightweight readiness state without touching UART or locks.
 */
bool printer_is_ready(void) {
    return s_printer.initialized;
}

/*
 * brief : printer_write_string.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: set deterministic text mode first, then stream validated ASCII payload.
 */
esp_err_t printer_write_string(const char* text) {
    static const uint8_t cmd_select_font_a[] = { 0x1B, 0x4D, 0x00 };  // Font A: 12x24
    static const uint8_t cmd_select_print_mode[] = { 0x1B, 0x21, 0x00 };
    static const uint8_t cmd_set_char_size[] = { 0x1D,
                                                 0x21,
                                                 0x00 };  // 1x width, 1x height
    esp_err_t ret = ESP_OK;

    if (!s_printer.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if ((text == NULL) || !_printer_text_is_ascii(text)) {
        return ESP_ERR_INVALID_ARG;
    }

    ret = _printer_take_lock();
    if (ret != ESP_OK) {
        return ret;
    }

    (void)_printer_wait_flow_ready();
    ret = _printer_write_block(cmd_select_font_a, sizeof(cmd_select_font_a));
    if (ret != ESP_OK) {
        _printer_give_lock();
        return ret;
    }

    (void)_printer_wait_flow_ready();
    ret = _printer_write_block(cmd_select_print_mode, sizeof(cmd_select_print_mode));
    if (ret != ESP_OK) {
        _printer_give_lock();
        return ret;
    }

    (void)_printer_wait_flow_ready();
    ret = _printer_write_block(cmd_set_char_size, sizeof(cmd_set_char_size));
    if (ret != ESP_OK) {
        _printer_give_lock();
        return ret;
    }

    (void)_printer_wait_flow_ready();
    ret = _printer_write_block((const uint8_t*)text, strlen(text));

    _printer_give_lock();
    return ret;
}

/*
 * brief : printer_image_via_bin.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: load image bytes from assets and transfer with chunked, lock-protected UART writes.
 */
esp_err_t printer_image_via_bin(const char* bin_name) {
    esp_err_t ret = ESP_OK;
    const uint8_t* bin_data = NULL;
    size_t data_len = 0U;

    if (!s_printer.initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    ret = access_assets_get_bin(bin_name, &bin_data, &data_len);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = _printer_take_lock();
    if (ret != ESP_OK) {
        return ret;
    }

    ret = _printer_write_chunk(bin_data, data_len, PRINTER_BULK_WRITE_CHUNK_BYTES);
    _printer_give_lock();
    return ret;
}

/*
 * brief : printer_detect_status.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: query printer status frame and merge telemetry with local battery sampling fallback.
 */
esp_err_t printer_detect_status(printer_detect_status_t* out_status) {
    const int calibration = 210;
    esp_err_t ret = ESP_OK;
    esp_err_t bat_ret = ESP_OK;
    uint8_t raw[PRINTER_STATUS_DETECT_RESPONSE_LEN] = { 0 };
    int rx_len = 0;
    TickType_t wait_ticks = pdMS_TO_TICKS((TickType_t)s_printer.write_timeout_ms);
    uint8_t cmd[2] = { 0x1BU, 0x76U };
    uint16_t printer_mv = 0U;
    bool printer_mv_valid = false;

    if (!s_printer.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (out_status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    ret = _printer_take_lock();
    if (ret != ESP_OK) {
        return ret;
    }

    (void)uart_flush_input(s_printer.uart_port);

    ret = _printer_write_block(cmd, sizeof(cmd));
    if (ret != ESP_OK) {
        _printer_give_lock();
        return ret;
    }

    rx_len = uart_read_bytes(s_printer.uart_port,
                             raw,
                             PRINTER_STATUS_DETECT_RESPONSE_LEN,
                             wait_ticks);
    _printer_give_lock();
    if (ret != ESP_OK) {
        return ret;
    }

    if (rx_len == 1) {
        out_status->tph_temperature_celsius = (raw[0] & (1 << 6)) ? 40u : 22u;
        out_status->paper_detect_raw = (raw[0] & (1 << 2)) ? 0u : 1u;
    }
    else if (rx_len == PRINTER_STATUS_DETECT_RESPONSE_LEN) {
        out_status->tph_temperature_celsius = raw[1];
        out_status->paper_detect_raw = bsp_common_read_u16_be(&raw[2]) >> 2;
        printer_mv = (uint16_t)(bsp_common_read_u16_be(&raw[4]) * 5 / 8);
        if (printer_mv > calibration) {
            printer_mv -= calibration;
        }
        else {
            printer_mv = 0U;
        }
        printer_mv_valid = true;
    }
    else {
        return ESP_ERR_INVALID_RESPONSE;
    }

    bat_ret = printer_read_battery_mv(&out_status->working_voltage_raw);
    if (bat_ret != ESP_OK) {
        if (printer_mv_valid) {
            out_status->working_voltage_raw = printer_mv;
        }
        else {
            out_status->working_voltage_raw = 0U;
        }
#if BATVOL_DIAG_ENABLE
        ESP_LOGW(TAG,
                 "batvol read failed: %s, fallback=%u mV",
                 esp_err_to_name(bat_ret),
                 (unsigned)out_status->working_voltage_raw);
#endif
    }

    return ESP_OK;
}

/*
 * brief : Read local battery voltage independently from printer communication.
 * input : battery_mv - destination for scaled battery voltage.
 * output: ESP_OK on success; otherwise argument, ADC state, or conversion error.
 * type  : public
 * theory: expose the board ADC measurement without requiring a printer UART response.
 */
esp_err_t printer_read_battery_mv(uint16_t* battery_mv) {
    if (battery_mv == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    return batvol_read_mv(BATVOL_UP_RESISTER, BATVOL_LOW_RESISTER, battery_mv);
}

/*
 * brief : printer_clear_cache.
 * input : none.
 * output: return value from this function.
 * type  : public
 * theory: send ESC @ to clear printer mode state and internal command context.
 */
esp_err_t printer_clear_cache(void) {
    const uint8_t cmd[] = { 0x1B, 0x40 };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_feed_lines.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: advance paper by a fixed line count via ESC/POS feed command.
 */
esp_err_t printer_feed_lines(uint8_t lines) {
    const uint8_t cmd[] = { 0x1B, 0x64, lines };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_print_and_feed_dots.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: print current buffer and move paper by raw dot distance for fine control.
 */
esp_err_t printer_print_and_feed_dots(uint8_t dots) {
    const uint8_t cmd[] = { 0x1B, 0x4A, dots };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_justification.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: update alignment mode so following text or barcode uses selected anchor.
 */
esp_err_t printer_set_justification(printer_justification_t mode) {
    if ((mode != PRINTER_JUSTIFY_LEFT) && (mode != PRINTER_JUSTIFY_CENTER)
        && (mode != PRINTER_JUSTIFY_RIGHT)) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t cmd[] = { 0x1B, 0x61, (uint8_t)mode };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_select_print_mode.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: set packed style bitmask (font/emphasis/double-size/underline) in one command.
 */
esp_err_t printer_select_print_mode(uint8_t mode_mask) {
    const uint8_t cmd[] = { 0x1B, 0x21, mode_mask };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_character_size.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: encode width and height multipliers into ESC/POS nibble format.
 */
esp_err_t printer_set_character_size(uint8_t width, uint8_t height) {
    uint8_t packed_size = 0;

    if ((width < 1U) || (width > 8U) || (height < 1U) || (height > 8U)) {
        return ESP_ERR_INVALID_ARG;
    }

    packed_size = (uint8_t)(((width - 1U) << 4) | (height - 1U));
    const uint8_t cmd[] = { 0x1D, 0x21, packed_size };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_bold.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: toggle emphasized text rendering with one binary mode flag.
 */
esp_err_t printer_set_bold(bool enable) {
    const uint8_t cmd[] = { 0x1B, 0x45, (uint8_t)(enable ? 1U : 0U) };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_underline.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: select underline mode and map semantic enum to ESC/POS value.
 */
esp_err_t printer_set_underline(printer_underline_t mode) {
    if ((mode != PRINTER_UNDERLINE_OFF) && (mode != PRINTER_UNDERLINE_THIN)
        && (mode != PRINTER_UNDERLINE_THICK)) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t cmd[] = { 0x1B, 0x2D, (uint8_t)mode };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_inverse.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: switch inverse print mode for subsequent glyph rasterization.
 */
esp_err_t printer_set_inverse(bool enable) {
    const uint8_t cmd[] = { 0x1D, 0x42, (uint8_t)(enable ? 1U : 0U) };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_upside_down.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: toggle upside-down print direction using dedicated mode command.
 */
esp_err_t printer_set_upside_down(bool enable) {
    const uint8_t cmd[] = { 0x1B, 0x7B, (uint8_t)(enable ? 1U : 0U) };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_line_spacing.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: set inter-line dot spacing to tune vertical density and readability.
 */
esp_err_t printer_set_line_spacing(uint8_t spacing_dots) {
    const uint8_t cmd[] = { 0x1B, 0x33, spacing_dots };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_reset_line_spacing.
 * input : none.
 * output: return value from this function.
 * type  : public
 * theory: restore line spacing to printer default after custom spacing usage.
 */
esp_err_t printer_reset_line_spacing(void) {
    const uint8_t cmd[] = { 0x1B, 0x32 };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_cut_paper.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: map logical full/partial cut mode to ESC/POS cutter opcode.
 */
esp_err_t printer_cut_paper(printer_cut_mode_t mode) {
    uint8_t cut_mode = 0;

    if ((mode != PRINTER_CUT_FULL) && (mode != PRINTER_CUT_PARTIAL)) {
        return ESP_ERR_INVALID_ARG;
    }

    cut_mode = (uint8_t)(mode == PRINTER_CUT_FULL ? 0U : 1U);
    const uint8_t cmd[] = { 0x1D, 0x56, cut_mode };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_hri_position.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: configure where human-readable barcode text is placed relative to bars.
 */
esp_err_t printer_set_hri_position(printer_hri_position_t position) {
    if ((position != PRINTER_HRI_NOT_PRINTED) && (position != PRINTER_HRI_ABOVE)
        && (position != PRINTER_HRI_BELOW)
        && (position != PRINTER_HRI_ABOVE_AND_BELOW)) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t cmd[] = { 0x1D, 0x48, (uint8_t)position };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_hri_font.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: select HRI text font variant used for barcode labels.
 */
esp_err_t printer_set_hri_font(printer_hri_font_t font) {
    if ((font != PRINTER_HRI_FONT_A) && (font != PRINTER_HRI_FONT_B)) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t cmd[] = { 0x1D, 0x66, (uint8_t)font };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_barcode_height.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: define barcode bar height in dots for scanner readability tuning.
 */
esp_err_t printer_set_barcode_height(uint8_t height_dots) {
    if (height_dots == 0U) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t cmd[] = { 0x1D, 0x68, height_dots };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_set_barcode_width.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: constrain barcode module width to supported printer/scanner range.
 */
esp_err_t printer_set_barcode_width(uint8_t width_dots) {
    if ((width_dots < 2U) || (width_dots > 6U)) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t cmd[] = { 0x1D, 0x77, width_dots };
    return _printer_write_block(cmd, sizeof(cmd));
}

/*
 * brief : printer_barcode_code128.
 * input : see parameters.
 * output: return value from this function.
 * type  : public
 * theory: pack CODE128 payload into ESC/POS frame with explicit length prefix.
 */
esp_err_t printer_barcode_code128(const uint8_t* data, size_t data_len) {
    uint8_t cmd[4U + PRINTER_MAX_BARCODE_BYTES] = { 0 };

    if ((data == NULL) || (data_len == 0U) || (data_len > PRINTER_MAX_BARCODE_BYTES)) {
        return ESP_ERR_INVALID_ARG;
    }

    cmd[0] = 0x1D;
    cmd[1] = 0x6B;
    cmd[2] = 0x49; /* CODE128 */
    cmd[3] = (uint8_t)data_len;
    memcpy(&cmd[4], data, data_len);

    return _printer_write_block(cmd, data_len + 4U);
}
