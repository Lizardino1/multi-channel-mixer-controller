#ifndef CONTROLLER_TRANSPORT_H
#define CONTROLLER_TRANSPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool controller_transport_init(void);
bool controller_transport_read_byte(uint8_t *byte, uint32_t timeout_ms);
bool controller_transport_write(const uint8_t *data, size_t length, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
