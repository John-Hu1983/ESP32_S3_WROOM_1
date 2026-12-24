#include "bus/signal/signal_bus.h"

#include <esp_check.h>

#define TAG "SignalBus"

static ESP_EVENT_DEFINE_BASE(SIGNAL_BUS_EVENT);

#define SIGNAL_QUEUE_SIZE 16
#define SIGNAL_MAX_PAYLOAD_SIZE 64

static esp_event_loop_handle_t signal_loop;

esp_err_t signal_init_bus(void) {
    if (signal_loop != NULL) {
        return ESP_OK;
    }

    const esp_event_loop_args_t args = {
        .queue_size = SIGNAL_QUEUE_SIZE,
        .task_name = "signal_bus",
        .task_priority = tskIDLE_PRIORITY + 1,
        .task_stack_size = 4096,
        .task_core_id = tskNO_AFFINITY,
    };
    ESP_RETURN_ON_ERROR(esp_event_loop_create(&args, &signal_loop), TAG,
                        "Could not start signal bus");
    return ESP_OK;
}

esp_err_t signal_subscribe_event(SignalEventId event_id, esp_event_handler_t callback, void* context) {
    ESP_RETURN_ON_FALSE(signal_loop != NULL, ESP_ERR_INVALID_STATE, TAG, "Signal bus has not been started");
    ESP_RETURN_ON_FALSE((unsigned)event_id < kSignalEventCount && callback != NULL, ESP_ERR_INVALID_ARG, TAG, "Invalid signal subscription");

    esp_event_handler_instance_t instance = NULL;
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register_with(
                            signal_loop, SIGNAL_BUS_EVENT, (int32_t)event_id, callback, context, &instance),
                        TAG, "Could not subscribe to signal");
    return ESP_OK;
}

esp_err_t signal_publish_event(SignalEventId event_id, const void* data, size_t data_size) {
    ESP_RETURN_ON_FALSE_ISR(!xPortInIsrContext(), ESP_ERR_INVALID_STATE, TAG, "Publish signals from a task, not an interrupt");
    ESP_RETURN_ON_FALSE(signal_loop != NULL, ESP_ERR_INVALID_STATE, TAG, "Signal bus has not been started");
    ESP_RETURN_ON_FALSE((unsigned)event_id < kSignalEventCount && (data == NULL) == (data_size == 0), ESP_ERR_INVALID_ARG, TAG, "Invalid signal ID or payload");
    ESP_RETURN_ON_FALSE(data_size <= SIGNAL_MAX_PAYLOAD_SIZE, ESP_ERR_INVALID_SIZE, TAG, "Signal payload is too large");

    ESP_RETURN_ON_ERROR(
        esp_event_post_to(signal_loop, SIGNAL_BUS_EVENT, (int32_t)event_id, data, data_size, 0), TAG,
        "Could not enqueue signal");
    return ESP_OK;
}
