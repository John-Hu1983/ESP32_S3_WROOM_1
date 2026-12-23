#ifndef _SIGNAL_BUS_H_
#define _SIGNAL_BUS_H_

#include <esp_event.h>

#include <stddef.h>
#include <stdint.h>
#include <type_traits>

using SignalEventId = int32_t;

/*
brief : Start the dedicated signal bus task once during board startup.
argu in: None. Call from the startup task before subscribing or publishing.
argu out: ESP_OK, including if already started, or an ESP-IDF error code.
*/
esp_err_t signal_init_bus();

/*
brief : Register one callback for an event ID on the background signal task.
argu in: event_id - nonnegative event ID; callback - handler called on delivery;
         context - optional caller data that must remain valid while the board runs.
argu out: ESP_OK or an ESP-IDF error code. Handler data is read-only and valid only
          for the duration of the callback.
*/
esp_err_t signal_subscribe_event(SignalEventId event_id, esp_event_handler_t callback,
                                 void* context = nullptr);

/*
brief : Queue a copy of the event payload without waiting for queue space.
argu in: event_id - nonnegative event ID; data - self-contained payload, or nullptr
         for an event with no payload; data_size - payload length in bytes (0-64).
         Call from a task, not an interrupt.
argu out: ESP_OK once queued, ESP_ERR_TIMEOUT if full, or another ESP-IDF error code.
*/
esp_err_t signal_publish_event(SignalEventId event_id, const void* data = nullptr,
                               size_t data_size = 0);

/*
brief : Publish a value payload without manually specifying its byte length.
argu in: event_id - nonnegative event ID; data - trivially copyable value without
         borrowed data. Call from a task, not an interrupt.
argu out: ESP_OK once queued, ESP_ERR_TIMEOUT if full, or another ESP-IDF error code.
*/
template <typename Payload>
esp_err_t signal_publish_event(SignalEventId event_id, const Payload& data) {
    static_assert(std::is_trivially_copyable_v<Payload> && !std::is_pointer_v<Payload> &&
                      !std::is_null_pointer_v<Payload>,
                  "Publish a self-contained value, or use the byte-buffer overload");
    return signal_publish_event(event_id, &data, sizeof(data));
}

#endif
