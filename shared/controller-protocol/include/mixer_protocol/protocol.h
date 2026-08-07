#ifndef MIXER_PROTOCOL_PROTOCOL_H
#define MIXER_PROTOCOL_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIXER_PROTOCOL_MAGIC_0 0xA5u
#define MIXER_PROTOCOL_MAGIC_1 0x5Au
#define MIXER_PROTOCOL_VERSION_MAJOR 1u
#define MIXER_PROTOCOL_VERSION_MINOR 0u
#define MIXER_PROTOCOL_HEADER_SIZE 10u
#define MIXER_PROTOCOL_CRC_SIZE 2u
#define MIXER_PROTOCOL_MAX_PAYLOAD 256u
#define MIXER_PROTOCOL_MAX_FRAME_SIZE \
    (MIXER_PROTOCOL_HEADER_SIZE + MIXER_PROTOCOL_MAX_PAYLOAD + MIXER_PROTOCOL_CRC_SIZE)
#define MIXER_PROTOCOL_MAX_CHANNELS 6u

typedef enum {
    MIXER_MSG_PING = 0x01,
    MIXER_MSG_PONG = 0x02,
    MIXER_MSG_GET_STATUS = 0x10,
    MIXER_MSG_STATUS = 0x11,
    MIXER_MSG_LOAD_RECIPE = 0x20,
    MIXER_MSG_START_BATCH = 0x21,
    MIXER_MSG_PAUSE_BATCH = 0x22,
    MIXER_MSG_RESUME_BATCH = 0x23,
    MIXER_MSG_ABORT_BATCH = 0x24,
    MIXER_MSG_ACK = 0x70,
    MIXER_MSG_NACK = 0x71,
    MIXER_MSG_FAULT = 0x72
} mixer_message_type_t;

typedef enum {
    MIXER_STATE_IDLE = 0,
    MIXER_STATE_READY = 1,
    MIXER_STATE_RUNNING = 2,
    MIXER_STATE_PAUSED = 3,
    MIXER_STATE_COMPLETE = 4,
    MIXER_STATE_FAULT = 5
} mixer_process_state_t;

typedef enum {
    MIXER_RESULT_OK = 0,
    MIXER_RESULT_INVALID_STATE = 1,
    MIXER_RESULT_INVALID_PAYLOAD = 2,
    MIXER_RESULT_RECIPE_MISMATCH = 3,
    MIXER_RESULT_UNSUPPORTED = 4,
    MIXER_RESULT_INTERNAL_ERROR = 5
} mixer_result_code_t;

typedef enum {
    MIXER_FAULT_NONE = 0,
    MIXER_FAULT_LINK_TIMEOUT = 1,
    MIXER_FAULT_PROTOCOL = 2,
    MIXER_FAULT_ACTUATOR = 3
} mixer_fault_code_t;

typedef struct {
    uint8_t version_major;
    uint8_t version_minor;
    uint8_t type;
    uint8_t flags;
    uint16_t sequence;
    uint16_t payload_length;
    uint8_t payload[MIXER_PROTOCOL_MAX_PAYLOAD];
} mixer_frame_t;

typedef struct {
    uint32_t recipe_id;
    uint32_t duration_ms;
    uint8_t channel_count;
    uint16_t channel_permille[MIXER_PROTOCOL_MAX_CHANNELS];
} mixer_recipe_t;

typedef struct {
    uint8_t state;
    uint16_t fault_code;
    uint32_t active_recipe_id;
    uint32_t elapsed_ms;
    uint8_t channel_count;
    uint16_t channel_permille[MIXER_PROTOCOL_MAX_CHANNELS];
} mixer_status_t;

typedef struct {
    uint8_t acknowledged_type;
    uint8_t result_code;
} mixer_ack_t;

typedef enum {
    MIXER_PARSE_NONE = 0,
    MIXER_PARSE_FRAME = 1,
    MIXER_PARSE_DROPPED = 2
} mixer_parse_result_t;

typedef struct {
    uint8_t buffer[MIXER_PROTOCOL_MAX_FRAME_SIZE];
    size_t length;
    size_t expected_length;
} mixer_parser_t;

uint16_t mixer_crc16_ccitt_false(const uint8_t *data, size_t length);

bool mixer_encode_frame(const mixer_frame_t *frame,
                        uint8_t *output,
                        size_t output_capacity,
                        size_t *output_length);

void mixer_parser_init(mixer_parser_t *parser);

mixer_parse_result_t mixer_parser_push(mixer_parser_t *parser,
                                       uint8_t byte,
                                       mixer_frame_t *frame_out);

bool mixer_encode_recipe_payload(const mixer_recipe_t *recipe,
                                 uint8_t *payload,
                                 size_t payload_capacity,
                                 uint16_t *payload_length);

bool mixer_decode_recipe_payload(const uint8_t *payload,
                                 uint16_t payload_length,
                                 mixer_recipe_t *recipe_out);

bool mixer_encode_status_payload(const mixer_status_t *status,
                                 uint8_t *payload,
                                 size_t payload_capacity,
                                 uint16_t *payload_length);

bool mixer_decode_status_payload(const uint8_t *payload,
                                 uint16_t payload_length,
                                 mixer_status_t *status_out);

bool mixer_encode_ack_payload(const mixer_ack_t *ack,
                              uint8_t *payload,
                              size_t payload_capacity,
                              uint16_t *payload_length);

bool mixer_decode_ack_payload(const uint8_t *payload,
                              uint16_t payload_length,
                              mixer_ack_t *ack_out);

#ifdef __cplusplus
}
#endif

#endif
