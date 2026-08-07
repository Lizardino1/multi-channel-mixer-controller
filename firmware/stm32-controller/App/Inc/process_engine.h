#ifndef PROCESS_ENGINE_H
#define PROCESS_ENGINE_H

#include <stdbool.h>
#include <stdint.h>

#include "mixer_protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

void process_engine_init(void);
mixer_result_code_t process_engine_load_recipe(const mixer_recipe_t *recipe);
mixer_result_code_t process_engine_start(uint32_t recipe_id, uint32_t now_ms);
mixer_result_code_t process_engine_pause(uint32_t now_ms);
mixer_result_code_t process_engine_resume(uint32_t now_ms);
mixer_result_code_t process_engine_abort(void);
void process_engine_tick(uint32_t now_ms);
void process_engine_link_timeout(void);
void process_engine_get_status(uint32_t now_ms, mixer_status_t *status_out);

#ifdef __cplusplus
}
#endif

#endif
