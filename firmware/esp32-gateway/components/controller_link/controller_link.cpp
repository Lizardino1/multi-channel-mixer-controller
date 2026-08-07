#include "controller_link.hpp"

#include <algorithm>
#include <cstring>

#include "driver/uart.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace {
constexpr char kTag[] = "controller_link";
constexpr uart_port_t kUart = UART_NUM_2;
constexpr std::size_t kRxChunkSize = 64u;
constexpr std::uint32_t kDefaultTimeoutMs = 600u;
constexpr std::uint32_t kHeartbeatPeriodMs = 1000u;

SemaphoreHandle_t as_mutex(void* handle)
{
    return static_cast<SemaphoreHandle_t>(handle);
}

void write_u32_le(std::uint8_t* data, std::uint32_t value)
{
    data[0] = static_cast<std::uint8_t>(value & 0xFFu);
    data[1] = static_cast<std::uint8_t>((value >> 8u) & 0xFFu);
    data[2] = static_cast<std::uint8_t>((value >> 16u) & 0xFFu);
    data[3] = static_cast<std::uint8_t>((value >> 24u) & 0xFFu);
}

void heartbeat_task(void* context)
{
    auto* link = static_cast<ControllerLink*>(context);
    bool have_state = false;
    bool was_online = false;

    for (;;) {
        const bool online = link->ping() == ESP_OK;
        if (!have_state || (online != was_online)) {
            if (online) {
                ESP_LOGI(kTag, "STM32 controller online");
            } else {
                ESP_LOGW(kTag, "STM32 controller offline");
            }
            have_state = true;
            was_online = online;
        }
        vTaskDelay(pdMS_TO_TICKS(kHeartbeatPeriodMs));
    }
}
}  // namespace

esp_err_t ControllerLink::initialize() noexcept
{
    if (initialized_) {
        return ESP_OK;
    }

    uart_config_t config{};
    config.baud_rate = CONFIG_MIXER_UART_BAUD;
    config.data_bits = UART_DATA_8_BITS;
    config.parity = UART_PARITY_DISABLE;
    config.stop_bits = UART_STOP_BITS_1;
    config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    config.rx_flow_ctrl_thresh = 0;
    config.source_clk = UART_SCLK_DEFAULT;

    ESP_RETURN_ON_ERROR(uart_param_config(kUart, &config), kTag, "uart_param_config failed");
    ESP_RETURN_ON_ERROR(
        uart_set_pin(kUart,
                     CONFIG_MIXER_UART_TX_GPIO,
                     CONFIG_MIXER_UART_RX_GPIO,
                     UART_PIN_NO_CHANGE,
                     UART_PIN_NO_CHANGE),
        kTag,
        "uart_set_pin failed");
    ESP_RETURN_ON_ERROR(uart_driver_install(kUart, 1024, 0, 0, nullptr, 0),
                        kTag,
                        "uart_driver_install failed");

    mutex_ = xSemaphoreCreateMutex();
    if (mutex_ == nullptr) {
        uart_driver_delete(kUart);
        return ESP_ERR_NO_MEM;
    }

    initialized_ = true;
    if (xTaskCreate(heartbeat_task, "controller_hb", 3072u, this, 5u, nullptr) != pdPASS) {
        initialized_ = false;
        vSemaphoreDelete(as_mutex(mutex_));
        mutex_ = nullptr;
        uart_driver_delete(kUart);
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(kTag,
             "UART link ready: UART2 TX=%d RX=%d baud=%d",
             CONFIG_MIXER_UART_TX_GPIO,
             CONFIG_MIXER_UART_RX_GPIO,
             CONFIG_MIXER_UART_BAUD);
    return ESP_OK;
}

esp_err_t ControllerLink::transact(std::uint8_t request_type,
                                   const std::uint8_t* payload,
                                   std::uint16_t payload_length,
                                   mixer_frame_t& response,
                                   std::uint32_t timeout_ms) noexcept
{
    mixer_frame_t request{};
    mixer_parser_t parser{};
    std::uint8_t encoded[MIXER_PROTOCOL_MAX_FRAME_SIZE]{};
    std::size_t encoded_length = 0u;
    std::uint16_t sequence;

    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }
    if (payload_length > MIXER_PROTOCOL_MAX_PAYLOAD) {
        return ESP_ERR_INVALID_ARG;
    }
    if ((payload_length > 0u) && (payload == nullptr)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(as_mutex(mutex_), pdMS_TO_TICKS(timeout_ms)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }

    sequence = next_sequence_++;
    if (next_sequence_ == 0u) {
        next_sequence_ = 1u;
    }

    request.version_major = MIXER_PROTOCOL_VERSION_MAJOR;
    request.version_minor = MIXER_PROTOCOL_VERSION_MINOR;
    request.type = request_type;
    request.sequence = sequence;
    request.payload_length = payload_length;
    if (payload_length > 0u) {
        std::memcpy(request.payload, payload, payload_length);
    }

    esp_err_t result = ESP_FAIL;
    do {
        if (!mixer_encode_frame(&request, encoded, sizeof(encoded), &encoded_length)) {
            result = ESP_ERR_INVALID_ARG;
            break;
        }

        (void)uart_flush_input(kUart);
        const int written = uart_write_bytes(kUart,
                                             reinterpret_cast<const char*>(encoded),
                                             encoded_length);
        if (written != static_cast<int>(encoded_length)) {
            result = ESP_FAIL;
            break;
        }
        if (uart_wait_tx_done(kUart, pdMS_TO_TICKS(100u)) != ESP_OK) {
            result = ESP_ERR_TIMEOUT;
            break;
        }

        mixer_parser_init(&parser);
        const TickType_t started = xTaskGetTickCount();
        const TickType_t timeout_ticks = std::max<TickType_t>(1u, pdMS_TO_TICKS(timeout_ms));

        while ((xTaskGetTickCount() - started) < timeout_ticks) {
            std::uint8_t rx[kRxChunkSize]{};
            const TickType_t elapsed = xTaskGetTickCount() - started;
            const TickType_t remaining = timeout_ticks - elapsed;
            const TickType_t wait = std::min<TickType_t>(remaining, pdMS_TO_TICKS(20u));
            const int count = uart_read_bytes(kUart, rx, sizeof(rx), wait);
            if (count < 0) {
                result = ESP_FAIL;
                break;
            }

            for (int i = 0; i < count; ++i) {
                mixer_frame_t candidate{};
                const mixer_parse_result_t parsed = mixer_parser_push(&parser, rx[i], &candidate);
                if ((parsed == MIXER_PARSE_FRAME) &&
                    (candidate.version_major == MIXER_PROTOCOL_VERSION_MAJOR) &&
                    (candidate.sequence == sequence)) {
                    response = candidate;
                    result = ESP_OK;
                    break;
                }
            }

            if (result == ESP_OK) {
                break;
            }
        }

        if (result != ESP_OK) {
            result = ESP_ERR_TIMEOUT;
        }
    } while (false);

    xSemaphoreGive(as_mutex(mutex_));
    return result;
}

esp_err_t ControllerLink::ping() noexcept
{
    mixer_frame_t response{};
    const esp_err_t transaction = transact(MIXER_MSG_PING, nullptr, 0u, response, kDefaultTimeoutMs);
    if (transaction != ESP_OK) {
        return transaction;
    }
    return response.type == MIXER_MSG_PONG ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}

esp_err_t ControllerLink::get_status(mixer_status_t& status) noexcept
{
    mixer_frame_t response{};
    ESP_RETURN_ON_ERROR(transact(MIXER_MSG_GET_STATUS, nullptr, 0u, response, kDefaultTimeoutMs),
                        kTag,
                        "GET_STATUS transaction failed");
    if ((response.type != MIXER_MSG_STATUS) ||
        !mixer_decode_status_payload(response.payload, response.payload_length, &status)) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    return ESP_OK;
}

esp_err_t ControllerLink::command(std::uint8_t request_type,
                                  const std::uint8_t* payload,
                                  std::uint16_t payload_length,
                                  mixer_result_code_t& result) noexcept
{
    mixer_frame_t response{};
    mixer_ack_t ack{};
    ESP_RETURN_ON_ERROR(transact(request_type,
                                 payload,
                                 payload_length,
                                 response,
                                 kDefaultTimeoutMs),
                        kTag,
                        "controller command transaction failed");

    if (((response.type != MIXER_MSG_ACK) && (response.type != MIXER_MSG_NACK)) ||
        !mixer_decode_ack_payload(response.payload, response.payload_length, &ack) ||
        (ack.acknowledged_type != request_type)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    result = static_cast<mixer_result_code_t>(ack.result_code);
    return ESP_OK;
}

esp_err_t ControllerLink::load_recipe(const mixer_recipe_t& recipe,
                                      mixer_result_code_t& result) noexcept
{
    std::uint8_t payload[MIXER_PROTOCOL_MAX_PAYLOAD]{};
    std::uint16_t payload_length = 0u;
    if (!mixer_encode_recipe_payload(&recipe, payload, sizeof(payload), &payload_length)) {
        return ESP_ERR_INVALID_ARG;
    }
    return command(MIXER_MSG_LOAD_RECIPE, payload, payload_length, result);
}

esp_err_t ControllerLink::start_batch(std::uint32_t recipe_id,
                                      mixer_result_code_t& result) noexcept
{
    std::uint8_t payload[4]{};
    write_u32_le(payload, recipe_id);
    return command(MIXER_MSG_START_BATCH, payload, sizeof(payload), result);
}

esp_err_t ControllerLink::pause_batch(mixer_result_code_t& result) noexcept
{
    return command(MIXER_MSG_PAUSE_BATCH, nullptr, 0u, result);
}

esp_err_t ControllerLink::resume_batch(mixer_result_code_t& result) noexcept
{
    return command(MIXER_MSG_RESUME_BATCH, nullptr, 0u, result);
}

esp_err_t ControllerLink::abort_batch(mixer_result_code_t& result) noexcept
{
    return command(MIXER_MSG_ABORT_BATCH, nullptr, 0u, result);
}
