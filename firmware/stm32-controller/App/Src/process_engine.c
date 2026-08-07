#include "process_engine.h"

#include "controller_outputs.h"

#include <string.h>

#define PROCESS_MIN_DURATION_MS 1000u
#define PROCESS_MAX_DURATION_MS (24u * 60u * 60u * 1000u)

static mixer_recipe_t s_recipe;
static mixer_process_state_t s_state;
static mixer_fault_code_t s_fault;
static uint32_t s_started_at_ms;
static uint32_t s_elapsed_ms;
static bool s_recipe_loaded;

static uint32_t elapsed_since(uint32_t now_ms, uint32_t start_ms)
{
    return now_ms - start_ms;
}

static void stop_outputs(void)
{
    controller_outputs_stop();
}

void process_engine_init(void)
{
    memset(&s_recipe, 0, sizeof(s_recipe));
    s_state = MIXER_STATE_IDLE;
    s_fault = MIXER_FAULT_NONE;
    s_started_at_ms = 0u;
    s_elapsed_ms = 0u;
    s_recipe_loaded = false;
    controller_outputs_init();
}

mixer_result_code_t process_engine_load_recipe(const mixer_recipe_t *recipe)
{
    uint8_t i;

    if (recipe == NULL) {
        return MIXER_RESULT_INVALID_PAYLOAD;
    }
    if ((s_state == MIXER_STATE_RUNNING) || (s_state == MIXER_STATE_PAUSED)) {
        return MIXER_RESULT_INVALID_STATE;
    }
    if ((recipe->duration_ms < PROCESS_MIN_DURATION_MS) ||
        (recipe->duration_ms > PROCESS_MAX_DURATION_MS) ||
        (recipe->channel_count == 0u) ||
        (recipe->channel_count > MIXER_PROTOCOL_MAX_CHANNELS)) {
        return MIXER_RESULT_INVALID_PAYLOAD;
    }
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        if (recipe->channel_permille[i] > 1000u) {
            return MIXER_RESULT_INVALID_PAYLOAD;
        }
    }

    s_recipe = *recipe;
    s_recipe_loaded = true;
    s_state = MIXER_STATE_READY;
    s_fault = MIXER_FAULT_NONE;
    s_elapsed_ms = 0u;
    stop_outputs();
    return MIXER_RESULT_OK;
}

mixer_result_code_t process_engine_start(uint32_t recipe_id, uint32_t now_ms)
{
    if ((!s_recipe_loaded) || (s_state != MIXER_STATE_READY)) {
        return MIXER_RESULT_INVALID_STATE;
    }
    if (recipe_id != s_recipe.recipe_id) {
        return MIXER_RESULT_RECIPE_MISMATCH;
    }
    if (!controller_outputs_apply(s_recipe.channel_permille, s_recipe.channel_count)) {
        s_state = MIXER_STATE_FAULT;
        s_fault = MIXER_FAULT_ACTUATOR;
        stop_outputs();
        return MIXER_RESULT_INTERNAL_ERROR;
    }

    s_started_at_ms = now_ms;
    s_elapsed_ms = 0u;
    s_state = MIXER_STATE_RUNNING;
    return MIXER_RESULT_OK;
}

mixer_result_code_t process_engine_pause(uint32_t now_ms)
{
    if (s_state != MIXER_STATE_RUNNING) {
        return MIXER_RESULT_INVALID_STATE;
    }

    s_elapsed_ms = elapsed_since(now_ms, s_started_at_ms);
    if (s_elapsed_ms > s_recipe.duration_ms) {
        s_elapsed_ms = s_recipe.duration_ms;
    }
    s_state = MIXER_STATE_PAUSED;
    stop_outputs();
    return MIXER_RESULT_OK;
}

mixer_result_code_t process_engine_resume(uint32_t now_ms)
{
    if (s_state != MIXER_STATE_PAUSED) {
        return MIXER_RESULT_INVALID_STATE;
    }
    if (!controller_outputs_apply(s_recipe.channel_permille, s_recipe.channel_count)) {
        s_state = MIXER_STATE_FAULT;
        s_fault = MIXER_FAULT_ACTUATOR;
        stop_outputs();
        return MIXER_RESULT_INTERNAL_ERROR;
    }

    s_started_at_ms = now_ms - s_elapsed_ms;
    s_state = MIXER_STATE_RUNNING;
    return MIXER_RESULT_OK;
}

mixer_result_code_t process_engine_abort(void)
{
    if ((s_state != MIXER_STATE_RUNNING) && (s_state != MIXER_STATE_PAUSED) &&
        (s_state != MIXER_STATE_READY) && (s_state != MIXER_STATE_COMPLETE)) {
        return MIXER_RESULT_INVALID_STATE;
    }

    stop_outputs();
    s_elapsed_ms = 0u;
    s_state = s_recipe_loaded ? MIXER_STATE_READY : MIXER_STATE_IDLE;
    s_fault = MIXER_FAULT_NONE;
    return MIXER_RESULT_OK;
}

void process_engine_tick(uint32_t now_ms)
{
    if (s_state != MIXER_STATE_RUNNING) {
        return;
    }

    s_elapsed_ms = elapsed_since(now_ms, s_started_at_ms);
    if (s_elapsed_ms >= s_recipe.duration_ms) {
        s_elapsed_ms = s_recipe.duration_ms;
        s_state = MIXER_STATE_COMPLETE;
        stop_outputs();
    }
}

void process_engine_link_timeout(void)
{
    if ((s_state == MIXER_STATE_RUNNING) || (s_state == MIXER_STATE_PAUSED)) {
        stop_outputs();
        s_state = MIXER_STATE_FAULT;
        s_fault = MIXER_FAULT_LINK_TIMEOUT;
    }
}

void process_engine_get_status(uint32_t now_ms, mixer_status_t *status_out)
{
    uint8_t i;

    if (status_out == NULL) {
        return;
    }

    process_engine_tick(now_ms);
    memset(status_out, 0, sizeof(*status_out));
    status_out->state = (uint8_t)s_state;
    status_out->fault_code = (uint16_t)s_fault;
    status_out->active_recipe_id = s_recipe_loaded ? s_recipe.recipe_id : 0u;
    status_out->elapsed_ms = s_elapsed_ms;
    status_out->channel_count = s_recipe_loaded ? s_recipe.channel_count : MIXER_PROTOCOL_MAX_CHANNELS;
    for (i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        status_out->channel_permille[i] = s_recipe_loaded ? s_recipe.channel_permille[i] : 0u;
    }
}
