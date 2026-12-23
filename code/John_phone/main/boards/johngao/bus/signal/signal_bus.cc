#include "bus/signal/signal_bus.h"

#include <esp_check.h>

#define TAG "SignalBus"

static ESP_EVENT_DEFINE_BASE(SIGNAL_BUS_EVENT);

constexpr int32_t kSignalQueueSize = 16;
constexpr size_t kSignalMaxPayloadSize = 64;

static esp_event_loop_handle_t signal_loop = nullptr;

esp_err_t signal_init_bus() {
    if (signal_loop != nullptr) {
        return ESP_OK;
    }

    const esp_event_loop_args_t args = {
        .queue_size = kSignalQueueSize,
        .task_name = "signal_bus",
        .task_priority = tskIDLE_PRIORITY + 1,
        .task_stack_size = 4096,
        .task_core_id = tskNO_AFFINITY,
    };
    ESP_RETURN_ON_ERROR(esp_event_loop_create(&args, &signal_loop), TAG,
                        "Could not start signal bus");
    return ESP_OK;
}

esp_err_t signal_subscribe_event(SignalEventId event_id, esp_event_handler_t callback,
                                 void* context) {
    ESP_RETURN_ON_FALSE(signal_loop != nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "Signal bus has not been started");
    ESP_RETURN_ON_FALSE(event_id >= 0 && callback != nullptr, ESP_ERR_INVALID_ARG, TAG,
                        "Invalid signal subscription");

    esp_event_handler_instance_t instance = nullptr;
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register_with(
                            signal_loop, SIGNAL_BUS_EVENT, event_id, callback, context, &instance),
                        TAG, "Could not subscribe to signal");
    return ESP_OK;
}

esp_err_t signal_publish_event(SignalEventId event_id, const void* data, size_t data_size) {
    ESP_RETURN_ON_FALSE_ISR(!xPortInIsrContext(), ESP_ERR_INVALID_STATE, TAG,
                            "Publish signals from a task, not an interrupt");
    ESP_RETURN_ON_FALSE(signal_loop != nullptr, ESP_ERR_INVALID_STATE, TAG,
                        "Signal bus has not been started");
    ESP_RETURN_ON_FALSE(event_id >= 0 && (data == nullptr) == (data_size == 0), ESP_ERR_INVALID_ARG,
                        TAG, "Invalid signal ID or payload");
    ESP_RETURN_ON_FALSE(data_size <= kSignalMaxPayloadSize, ESP_ERR_INVALID_SIZE, TAG,
                        "Signal payload is too large");

    ESP_RETURN_ON_ERROR(
        esp_event_post_to(signal_loop, SIGNAL_BUS_EVENT, event_id, data, data_size, 0), TAG,
        "Could not enqueue signal");
    return ESP_OK;
}
