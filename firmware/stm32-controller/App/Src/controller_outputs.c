#include "controller_outputs.h"

#include <string.h>

/*
 * Hardware output backend intentionally defaults to a safe no-output implementation.
 * The electrical actuator interface was never specified for this portfolio project.
 * Keeping this boundary explicit prevents arbitrary GPIO/PWM assignments from being
 * mistaken for production motor control while leaving the process/controller logic real.
 */
static uint16_t s_last_command[MIXER_PROTOCOL_MAX_CHANNELS];

void controller_outputs_init(void)
{
    controller_outputs_stop();
}

bool controller_outputs_apply(const uint16_t channel_permille[MIXER_PROTOCOL_MAX_CHANNELS],
                              uint8_t channel_count)
{
    uint8_t i;

    if ((channel_permille == NULL) || (channel_count > MIXER_PROTOCOL_MAX_CHANNELS)) {
        return false;
    }

    memset(s_last_command, 0, sizeof(s_last_command));
    for (i = 0u; i < channel_count; ++i) {
        if (channel_permille[i] > 1000u) {
            return false;
        }
        s_last_command[i] = channel_permille[i];
    }

    return true;
}

void controller_outputs_stop(void)
{
    memset(s_last_command, 0, sizeof(s_last_command));
}
