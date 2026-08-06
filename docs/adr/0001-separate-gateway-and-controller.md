# ADR 0001: Separate gateway and real-time controller

- Status: Accepted
- Date: 2026-08-05

## Context

The Arduino prototype combines the web interface, connectivity, persistence, and actuator control in one ESP32 firmware image.

## Decision

Use an ESP32 running ESP-IDF as the connectivity and web gateway. Use an STM32 as the authority for process control, interlocks, timing, faults, and actuator commands.

## Consequences

- A versioned communication protocol is required between the two controllers.
- The ESP32 must not directly energize process actuators in the target architecture.
- The STM32 must remain safe when the ESP32 is unavailable or restarts.
- Both firmware projects require independent builds and coordinated compatibility tests.
