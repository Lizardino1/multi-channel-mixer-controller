#include "controller_app.h"

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"

#include "controller_transport.h"
#include "mixer_protocol/protocol.h"
#include "process_engine.h"

#include <stdbool.h>
#include <string.h>

#define CONTROLLER_LINK_TIMEOUT_MS 3000u
#define CONTROLLER_TX_TIMEOUT_MS 100u
#define CONTROLLER_RX_POLL_MS 10u

static mixer_parser_t s_parser;
static uint32_t s_last_valid_frame_ms;

static void send_frame(uint8_t type,
                       uint16_t sequence,
                       const uint8_t *payload,
                       uint16_t payload_length)
{
    mixer_frame_t frame = {0};
    uint8_t encoded[MIXER_PROTOCOL_MAX_FRAME_SIZE];
    size_t encoded_length = 0u;

    frame.version_major = MIXER_PROTOCOL_VERSION_MAJOR;
    frame.version_minor = MIXER_PROTOCOL_VERSION_MINOR;
    frame.type = type;
    frame.sequence = sequence;
    frame.payload_length = payload_length;
    if ((payload_length > 0u) && (payload != NULL)) {
        memcpy(frame.payload, payload, payload_length);
    }

    if (mixer_encode_frame(&frame, encoded, sizeof(encoded), &encoded_length)) {
        (void)controller_transport_write(encoded, encoded_length, CONTROLLER_TX_TIMEOUT_MS);
    }
}

static void send_ack(uint16_t sequence,
                     uint8_t request_type,
                     mixer_result_code_t result)
{
    mixer_ack_t ack = {0};
    uint8_t payload[8];
    uint16_t payload_length = 0u;

    ack.acknowledged_type = request_type;
    ack.result_code = (uint8_t)result;
    if (!mixer_encode_ack_payload(&ack, payload, sizeof(payload), &payload_length)) {
        return;
    }

    send_frame(result == MIXER_RESULT_OK ? MIXER_MSG_ACK : MIXER_MSG_NACK,
               sequence,
               payload,
               payload_length);
}

static void handle_status_request(uint16_t sequence, uint32_t now_ms)
{
    mixer_status_t status = {0};
    uint8_t payload[MIXER_PROTOCOL_MAX_PAYLOAD];
    uint16_t payload_length = 0u;

    process_engine_get_status(now_ms, &status);
    if (mixer_encode_status_payload(&status, payload, sizeof(payload), &payload_length)) {
        send_frame(MIXER_MSG_STATUS, sequence, payload, payload_length);
    }
}

static uint32_t decode_u32_le(const uint8_t *payload)
{
    return (uint32_t)payload[0] |
           ((uint32_t)payload[1] << 8u) |
           ((uint32_t)payload[2] << 16u) |
           ((uint32_t)payload[3] << 24u);
}

static void handle_frame(const mixer_frame_t *frame, uint32_t now_ms)
{
    mixer_result_code_t result = MIXER_RESULT_OK;

    if (frame->version_major != MIXER_PROTOCOL_VERSION_MAJOR) {
        send_ack(frame->sequence, frame->type, MIXER_RESULT_UNSUPPORTED);
        return;
    }

    s_last_valid_frame_ms = now_ms;

    switch (frame->type) {
        case MIXER_MSG_PING:
            send_frame(MIXER_MSG_PONG, frame->sequence, frame->payload, frame->payload_length);
            break;

        case MIXER_MSG_GET_STATUS:
            if (frame->payload_length != 0u) {
                send_ack(frame->sequence, frame->type, MIXER_RESULT_INVALID_PAYLOAD);
            } else {
                handle_status_request(frame->sequence, now_ms);
            }
            break;

        case MIXER_MSG_LOAD_RECIPE: {
            mixer_recipe_t recipe = {0};
            if (!mixer_decode_recipe_payload(frame->payload, frame->payload_length, &recipe)) {
                result = MIXER_RESULT_INVALID_PAYLOAD;
            } else {
                result = process_engine_load_recipe(&recipe);
            }
            send_ack(frame->sequence, frame->type, result);
            break;
        }

        case MIXER_MSG_START_BATCH:
            if (frame->payload_length != 4u) {
                result = MIXER_RESULT_INVALID_PAYLOAD;
            } else {
                result = process_engine_start(decode_u32_le(frame->payload), now_ms);
            }
            send_ack(frame->sequence, frame->type, result);
            break;

        case MIXER_MSG_PAUSE_BATCH:
            result = (frame->payload_length == 0u)
                         ? process_engine_pause(now_ms)
                         : MIXER_RESULT_INVALID_PAYLOAD;
            send_ack(frame->sequence, frame->type, result);
            break;

        case MIXER_MSG_RESUME_BATCH:
            result = (frame->payload_length == 0u)
                         ? process_engine_resume(now_ms)
                         : MIXER_RESULT_INVALID_PAYLOAD;
            send_ack(frame->sequence, frame->type, result);
            break;

        case MIXER_MSG_ABORT_BATCH:
            result = (frame->payload_length == 0u)
                         ? process_engine_abort()
                         : MIXER_RESULT_INVALID_PAYLOAD;
            send_ack(frame->sequence, frame->type, result);
            break;

        default:
            send_ack(frame->sequence, frame->type, MIXER_RESULT_UNSUPPORTED);
            break;
    }
}

void controller_app_run(void)
{
    mixer_frame_t frame = {0};

    process_engine_init();
    mixer_parser_init(&s_parser);
    s_last_valid_frame_ms = HAL_GetTick();

    if (!controller_transport_init()) {
        process_engine_link_timeout();
        for (;;) {
            vTaskDelay(pdMS_TO_TICKS(1000u));
        }
    }

    for (;;) {
        uint8_t byte = 0u;
        const uint32_t now_ms = HAL_GetTick();

        process_engine_tick(now_ms);
        if ((uint32_t)(now_ms - s_last_valid_frame_ms) > CONTROLLER_LINK_TIMEOUT_MS) {
            process_engine_link_timeout();
        }

        if (controller_transport_read_byte(&byte, CONTROLLER_RX_POLL_MS)) {
            const mixer_parse_result_t parse_result = mixer_parser_push(&s_parser, byte, &frame);
            if (parse_result == MIXER_PARSE_FRAME) {
                handle_frame(&frame, HAL_GetTick());
            }
        } else {
            taskYIELD();
        }
    }
}
