# ADR 0002: Use direct 3.3 V UART as the controller transport

- Status: Accepted
- Date: 2026-08-07

## Context

The project originally considered CAN or RS-485 as a later transport. For this portfolio scope, adding another physical layer increases hardware and integration work without improving the architecture being demonstrated: separation between connectivity and deterministic process control.

## Decision

The ESP32 gateway and STM32 controller communicate through direct 3.3 V UART at 115200 8N1.

Reference mapping:

- ESP32 GPIO17 TX -> STM32 PA3 / USART2 RX;
- ESP32 GPIO16 RX <- STM32 PA2 / USART2 TX;
- common ground.

The transport carries the platform-independent controller protocol v1. Framing, versioning, sequence numbers, CRC, ACK/NACK and parser recovery remain independent of UART.

CAN, RS-485 and ESP32 OTA are outside the project scope.

## Consequences

Positive:

- one transport to build, test and document;
- lower hardware complexity;
- protocol remains reusable;
- clear portfolio story without unnecessary technologies.

Trade-offs:

- direct TTL is intended for short, same-enclosure wiring;
- it is not a substitute for an isolated or noise-hardened industrial field bus;
- production deployment would require electrical validation for the actual installation.
