#ifndef CONTROLLER_OUTPUTS_H
#define CONTROLLER_OUTPUTS_H

#include <stdbool.h>
#include <stdint.h>

#include "mixer_protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

void controller_outputs_init(void);
bool controller_outputs_apply(const uint16_t channel_permille[MIXER_PROTOCOL_MAX_CHANNELS],
                              uint8_t channel_count);
void controller_outputs_stop(void);

#ifdef __cplusplus
}
#endif

#endif
