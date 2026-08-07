# Controller protocol v1

Platform-independent C11 library shared by the ESP32 gateway, STM32 controller and host tests.

Frame format (little-endian):

| Offset | Field | Size |
|---:|---|---:|
| 0 | Magic `0xA5` | 1 |
| 1 | Magic `0x5A` | 1 |
| 2 | Major version | 1 |
| 3 | Minor version | 1 |
| 4 | Message type | 1 |
| 5 | Flags | 1 |
| 6 | Sequence | 2 |
| 8 | Payload length | 2 |
| 10 | Payload | 0..256 |
| var | CRC-16/CCITT-FALSE | 2 |

The protocol uses explicit serialization. C structs are never transmitted as raw memory.

Implemented messages: `PING`, `PONG`, `GET_STATUS`, `STATUS`, `LOAD_RECIPE`, `START_BATCH`, `PAUSE_BATCH`, `RESUME_BATCH`, `ABORT_BATCH`, `ACK`, `NACK`, and `FAULT`.
