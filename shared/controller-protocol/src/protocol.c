#include "mixer_protocol/protocol.h"

#include <string.h>

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8u));
}

static uint32_t read_u32_le(const uint8_t *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8u) |
           ((uint32_t)data[2] << 16u) |
           ((uint32_t)data[3] << 24u);
}

static void write_u16_le(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value & 0xFFu);
    data[1] = (uint8_t)((value >> 8u) & 0xFFu);
}

static void write_u32_le(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)(value & 0xFFu);
    data[1] = (uint8_t)((value >> 8u) & 0xFFu);
    data[2] = (uint8_t)((value >> 16u) & 0xFFu);
    data[3] = (uint8_t)((value >> 24u) & 0xFFu);
}

uint16_t mixer_crc16_ccitt_false(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFFu;
    size_t index;

    if ((data == NULL) && (length != 0u)) {
        return 0u;
    }

    for (index = 0u; index < length; ++index) {
        uint8_t bit;
        crc ^= (uint16_t)data[index] << 8u;
        for (bit = 0u; bit < 8u; ++bit) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)((crc << 1u) ^ 0x1021u);
            } else {
                crc <<= 1u;
            }
        }
    }

    return crc;
}

bool mixer_encode_frame(const mixer_frame_t *frame,
                        uint8_t *output,
                        size_t output_capacity,
                        size_t *output_length)
{
    size_t frame_length;
    uint16_t crc;

    if ((frame == NULL) || (output == NULL) || (output_length == NULL)) {
        return false;
    }
    if (frame->payload_length > MIXER_PROTOCOL_MAX_PAYLOAD) {
        return false;
    }

    frame_length = MIXER_PROTOCOL_HEADER_SIZE + frame->payload_length + MIXER_PROTOCOL_CRC_SIZE;
    if (output_capacity < frame_length) {
        return false;
    }

    output[0] = MIXER_PROTOCOL_MAGIC_0;
    output[1] = MIXER_PROTOCOL_MAGIC_1;
    output[2] = frame->version_major;
    output[3] = frame->version_minor;
    output[4] = frame->type;
    output[5] = frame->flags;
    write_u16_le(&output[6], frame->sequence);
    write_u16_le(&output[8], frame->payload_length);

    if (frame->payload_length > 0u) {
        memcpy(&output[MIXER_PROTOCOL_HEADER_SIZE], frame->payload, frame->payload_length);
    }

    crc = mixer_crc16_ccitt_false(output, MIXER_PROTOCOL_HEADER_SIZE + frame->payload_length);
    write_u16_le(&output[MIXER_PROTOCOL_HEADER_SIZE + frame->payload_length], crc);
    *output_length = frame_length;
    return true;
}

void mixer_parser_init(mixer_parser_t *parser)
{
    if (parser != NULL) {
        parser->length = 0u;
        parser->expected_length = 0u;
    }
}

static void parser_restart_with_byte(mixer_parser_t *parser, uint8_t byte)
{
    parser->length = 0u;
    parser->expected_length = 0u;
    if (byte == MIXER_PROTOCOL_MAGIC_0) {
        parser->buffer[0] = byte;
        parser->length = 1u;
    }
}

mixer_parse_result_t mixer_parser_push(mixer_parser_t *parser,
                                       uint8_t byte,
                                       mixer_frame_t *frame_out)
{
    uint16_t payload_length;
    uint16_t expected_crc;
    uint16_t actual_crc;

    if ((parser == NULL) || (frame_out == NULL)) {
        return MIXER_PARSE_DROPPED;
    }

    if (parser->length == 0u) {
        if (byte == MIXER_PROTOCOL_MAGIC_0) {
            parser->buffer[0] = byte;
            parser->length = 1u;
        }
        return MIXER_PARSE_NONE;
    }

    if (parser->length == 1u) {
        if (byte == MIXER_PROTOCOL_MAGIC_1) {
            parser->buffer[1] = byte;
            parser->length = 2u;
        } else if (byte == MIXER_PROTOCOL_MAGIC_0) {
            parser->buffer[0] = byte;
        } else {
            parser->length = 0u;
        }
        return MIXER_PARSE_NONE;
    }

    if (parser->length >= sizeof(parser->buffer)) {
        parser_restart_with_byte(parser, byte);
        return MIXER_PARSE_DROPPED;
    }

    parser->buffer[parser->length++] = byte;

    if (parser->length == MIXER_PROTOCOL_HEADER_SIZE) {
        payload_length = read_u16_le(&parser->buffer[8]);
        if (payload_length > MIXER_PROTOCOL_MAX_PAYLOAD) {
            parser_restart_with_byte(parser, byte);
            return MIXER_PARSE_DROPPED;
        }
        parser->expected_length = MIXER_PROTOCOL_HEADER_SIZE + payload_length + MIXER_PROTOCOL_CRC_SIZE;
    }

    if ((parser->expected_length == 0u) || (parser->length < parser->expected_length)) {
        return MIXER_PARSE_NONE;
    }

    if (parser->length != parser->expected_length) {
        parser_restart_with_byte(parser, byte);
        return MIXER_PARSE_DROPPED;
    }

    payload_length = read_u16_le(&parser->buffer[8]);
    expected_crc = read_u16_le(&parser->buffer[MIXER_PROTOCOL_HEADER_SIZE + payload_length]);
    actual_crc = mixer_crc16_ccitt_false(parser->buffer, MIXER_PROTOCOL_HEADER_SIZE + payload_length);

    if (expected_crc != actual_crc) {
        parser_restart_with_byte(parser, byte);
        return MIXER_PARSE_DROPPED;
    }

    frame_out->version_major = parser->buffer[2];
    frame_out->version_minor = parser->buffer[3];
    frame_out->type = parser->buffer[4];
    frame_out->flags = parser->buffer[5];
    frame_out->sequence = read_u16_le(&parser->buffer[6]);
    frame_out->payload_length = payload_length;
    if (payload_length > 0u) {
        memcpy(frame_out->payload, &parser->buffer[MIXER_PROTOCOL_HEADER_SIZE], payload_length);
    }

    parser->length = 0u;
    parser->expected_length = 0u;
    return MIXER_PARSE_FRAME;
}

bool mixer_encode_recipe_payload(const mixer_recipe_t *recipe,
                                 uint8_t *payload,
                                 size_t payload_capacity,
                                 uint16_t *payload_length)
{
    const uint16_t required = (uint16_t)(9u + (2u * MIXER_PROTOCOL_MAX_CHANNELS));
    size_t i;

    if ((recipe == NULL) || (payload == NULL) || (payload_length == NULL)) {
        return false;
    }
    if ((recipe->channel_count == 0u) || (recipe->channel_count > MIXER_PROTOCOL_MAX_CHANNELS)) {
        return false;
    }
    if (payload_capacity < required) {
        return false;
    }

    write_u32_le(&payload[0], recipe->recipe_id);
    write_u32_le(&payload[4], recipe->duration_ms);
    payload[8] = recipe->channel_count;
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        if (recipe->channel_permille[i] > 1000u) {
            return false;
        }
        write_u16_le(&payload[9u + (2u * i)], recipe->channel_permille[i]);
    }

    *payload_length = required;
    return true;
}

bool mixer_decode_recipe_payload(const uint8_t *payload,
                                 uint16_t payload_length,
                                 mixer_recipe_t *recipe_out)
{
    const uint16_t required = (uint16_t)(9u + (2u * MIXER_PROTOCOL_MAX_CHANNELS));
    size_t i;

    if ((payload == NULL) || (recipe_out == NULL) || (payload_length != required)) {
        return false;
    }

    recipe_out->recipe_id = read_u32_le(&payload[0]);
    recipe_out->duration_ms = read_u32_le(&payload[4]);
    recipe_out->channel_count = payload[8];
    if ((recipe_out->channel_count == 0u) ||
        (recipe_out->channel_count > MIXER_PROTOCOL_MAX_CHANNELS)) {
        return false;
    }

    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        recipe_out->channel_permille[i] = read_u16_le(&payload[9u + (2u * i)]);
        if (recipe_out->channel_permille[i] > 1000u) {
            return false;
        }
    }

    return true;
}

bool mixer_encode_status_payload(const mixer_status_t *status,
                                 uint8_t *payload,
                                 size_t payload_capacity,
                                 uint16_t *payload_length)
{
    const uint16_t required = (uint16_t)(12u + (2u * MIXER_PROTOCOL_MAX_CHANNELS));
    size_t i;

    if ((status == NULL) || (payload == NULL) || (payload_length == NULL)) {
        return false;
    }
    if (status->channel_count > MIXER_PROTOCOL_MAX_CHANNELS) {
        return false;
    }
    if (payload_capacity < required) {
        return false;
    }

    payload[0] = status->state;
    write_u16_le(&payload[1], status->fault_code);
    write_u32_le(&payload[3], status->active_recipe_id);
    write_u32_le(&payload[7], status->elapsed_ms);
    payload[11] = status->channel_count;
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        write_u16_le(&payload[12u + (2u * i)], status->channel_permille[i]);
    }

    *payload_length = required;
    return true;
}

bool mixer_decode_status_payload(const uint8_t *payload,
                                 uint16_t payload_length,
                                 mixer_status_t *status_out)
{
    const uint16_t required = (uint16_t)(12u + (2u * MIXER_PROTOCOL_MAX_CHANNELS));
    size_t i;

    if ((payload == NULL) || (status_out == NULL) || (payload_length != required)) {
        return false;
    }

    status_out->state = payload[0];
    status_out->fault_code = read_u16_le(&payload[1]);
    status_out->active_recipe_id = read_u32_le(&payload[3]);
    status_out->elapsed_ms = read_u32_le(&payload[7]);
    status_out->channel_count = payload[11];
    if (status_out->channel_count > MIXER_PROTOCOL_MAX_CHANNELS) {
        return false;
    }
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        status_out->channel_permille[i] = read_u16_le(&payload[12u + (2u * i)]);
    }

    return true;
}

bool mixer_encode_ack_payload(const mixer_ack_t *ack,
                              uint8_t *payload,
                              size_t payload_capacity,
                              uint16_t *payload_length)
{
    if ((ack == NULL) || (payload == NULL) || (payload_length == NULL) || (payload_capacity < 2u)) {
        return false;
    }

    payload[0] = ack->acknowledged_type;
    payload[1] = ack->result_code;
    *payload_length = 2u;
    return true;
}

bool mixer_decode_ack_payload(const uint8_t *payload,
                              uint16_t payload_length,
                              mixer_ack_t *ack_out)
{
    if ((payload == NULL) || (ack_out == NULL) || (payload_length != 2u)) {
        return false;
    }

    ack_out->acknowledged_type = payload[0];
    ack_out->result_code = payload[1];
    return true;
}
