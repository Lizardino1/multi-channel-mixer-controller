#include "mixer_protocol/protocol.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_crc_golden_vector(void)
{
    static const uint8_t data[] = "123456789";
    assert(mixer_crc16_ccitt_false(data, 9u) == 0x29B1u);
}

static void test_encode_decode_frame(void)
{
    mixer_frame_t frame = {0};
    mixer_frame_t decoded = {0};
    mixer_parser_t parser;
    uint8_t encoded[MIXER_PROTOCOL_MAX_FRAME_SIZE];
    size_t encoded_length = 0u;
    size_t i;
    int frame_count = 0;

    frame.version_major = MIXER_PROTOCOL_VERSION_MAJOR;
    frame.version_minor = MIXER_PROTOCOL_VERSION_MINOR;
    frame.type = MIXER_MSG_PING;
    frame.sequence = 0x1234u;
    frame.payload_length = 3u;
    frame.payload[0] = 0x11u;
    frame.payload[1] = 0x22u;
    frame.payload[2] = 0x33u;

    assert(mixer_encode_frame(&frame, encoded, sizeof(encoded), &encoded_length));
    mixer_parser_init(&parser);
    for (i = 0u; i < encoded_length; ++i) {
        if (mixer_parser_push(&parser, encoded[i], &decoded) == MIXER_PARSE_FRAME) {
            ++frame_count;
        }
    }

    assert(frame_count == 1);
    assert(decoded.sequence == frame.sequence);
    assert(decoded.type == frame.type);
    assert(decoded.payload_length == frame.payload_length);
    assert(memcmp(decoded.payload, frame.payload, frame.payload_length) == 0);
}

static void test_parser_recovers_after_noise_and_bad_crc(void)
{
    mixer_frame_t frame = {0};
    mixer_frame_t decoded = {0};
    mixer_parser_t parser;
    uint8_t encoded[MIXER_PROTOCOL_MAX_FRAME_SIZE];
    size_t encoded_length = 0u;
    size_t i;
    int frame_count = 0;

    frame.version_major = MIXER_PROTOCOL_VERSION_MAJOR;
    frame.version_minor = MIXER_PROTOCOL_VERSION_MINOR;
    frame.type = MIXER_MSG_GET_STATUS;
    frame.sequence = 7u;
    assert(mixer_encode_frame(&frame, encoded, sizeof(encoded), &encoded_length));

    mixer_parser_init(&parser);
    (void)mixer_parser_push(&parser, 0x00u, &decoded);
    (void)mixer_parser_push(&parser, 0xA5u, &decoded);
    (void)mixer_parser_push(&parser, 0x00u, &decoded);

    encoded[encoded_length - 1u] ^= 0xFFu;
    for (i = 0u; i < encoded_length; ++i) {
        (void)mixer_parser_push(&parser, encoded[i], &decoded);
    }

    encoded[encoded_length - 1u] ^= 0xFFu;
    for (i = 0u; i < encoded_length; ++i) {
        if (mixer_parser_push(&parser, encoded[i], &decoded) == MIXER_PARSE_FRAME) {
            ++frame_count;
        }
    }

    assert(frame_count == 1);
    assert(decoded.type == MIXER_MSG_GET_STATUS);
}

static void test_recipe_and_status_payloads(void)
{
    mixer_recipe_t recipe = {0};
    mixer_recipe_t decoded_recipe = {0};
    mixer_status_t status = {0};
    mixer_status_t decoded_status = {0};
    uint8_t payload[MIXER_PROTOCOL_MAX_PAYLOAD];
    uint16_t payload_length = 0u;
    size_t i;

    recipe.recipe_id = 42u;
    recipe.duration_ms = 60000u;
    recipe.channel_count = MIXER_PROTOCOL_MAX_CHANNELS;
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        recipe.channel_permille[i] = (uint16_t)(100u * (i + 1u));
    }

    assert(mixer_encode_recipe_payload(&recipe, payload, sizeof(payload), &payload_length));
    assert(mixer_decode_recipe_payload(payload, payload_length, &decoded_recipe));
    assert(memcmp(&recipe, &decoded_recipe, sizeof(recipe)) == 0);

    status.state = MIXER_STATE_RUNNING;
    status.active_recipe_id = recipe.recipe_id;
    status.elapsed_ms = 12000u;
    status.channel_count = MIXER_PROTOCOL_MAX_CHANNELS;
    memcpy(status.channel_permille, recipe.channel_permille, sizeof(status.channel_permille));

    assert(mixer_encode_status_payload(&status, payload, sizeof(payload), &payload_length));
    assert(mixer_decode_status_payload(payload, payload_length, &decoded_status));
    assert(memcmp(&status, &decoded_status, sizeof(status)) == 0);
}

static void test_rejects_invalid_payloads(void)
{
    mixer_recipe_t recipe = {0};
    uint8_t payload[MIXER_PROTOCOL_MAX_PAYLOAD];
    uint16_t payload_length = 0u;

    recipe.recipe_id = 1u;
    recipe.duration_ms = 1000u;
    recipe.channel_count = MIXER_PROTOCOL_MAX_CHANNELS;
    recipe.channel_permille[0] = 1001u;
    assert(!mixer_encode_recipe_payload(&recipe, payload, sizeof(payload), &payload_length));
}

int main(void)
{
    test_crc_golden_vector();
    test_encode_decode_frame();
    test_parser_recovers_after_noise_and_bad_crc();
    test_recipe_and_status_payloads();
    test_rejects_invalid_payloads();
    puts("mixer protocol tests: OK");
    return 0;
}
