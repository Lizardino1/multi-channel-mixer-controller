<img width="1600" height="1204" alt="3343a244-594b-409d-9be4-6eaa13033890" src="https://github.com/user-attachments/assets/bbca7e4c-3714-43ea-b103-a36a1636dcdd" />
<img width="1600" height="900" alt="fb3bd44a-3b86-4e0c-a642-c132e0a2b59a" src="https://github.com/user-attachments/assets/339914cd-d854-49aa-a43b-0fd0f9e1c988" />

# Multi-Channel Mixer Controller

Portfolio firmware for a six-channel mixer/doser split across two MCUs:

```text
Browser / embedded UI
        |
        | HTTP
        v
ESP32 gateway (ESP-IDF 6.0.2)
        |
        | UART TTL 3.3 V, 115200 8N1
        | binary protocol v1
        v
STM32G474CEU6 controller (170 MHz + FreeRTOS)
        |
        +-- process state machine
        +-- recipe validation
        +-- channel setpoints
        +-- fail-safe link handling
        +-- actuator abstraction
```

The ESP32 is the connectivity/UI gateway. The STM32 is the process authority. HTTP success is never treated as physical actuation confirmation; every process command is acknowledged by the controller protocol. A gateway heartbeat keeps the MCU link alive independently of whether a browser is open.

## Final project scope

Implemented:

- ESP32 SoftAP and embedded web interface;
- HTTP status, recipe and batch-control endpoints;
- versioned binary protocol shared in pure C;
- CRC-16/CCITT-FALSE, sequence numbers and incremental parser;
- UART transport between ESP32 and STM32;
- STM32 process states: `IDLE`, `READY`, `RUNNING`, `PAUSED`, `COMPLETE`, `FAULT`;
- six-channel recipe validation;
- gateway heartbeat independent of the browser and communication-loss fail-safe while a batch is active;
- reproducible ESP-IDF and STM32 builds;
- host protocol tests and GitHub Actions;
- legacy Arduino baseline preserved under `firmware/legacy/`.

Deliberately out of scope:

- CAN / RS-485;
- OTA;
- cloud services;
- safety certification;
- a production motor/drive electrical backend.

The actuator electrical interface was never specified, so the STM32 ships with a safe no-output backend in `firmware/stm32-controller/App/Src/controller_outputs.c`. The process logic is complete, but real motors must not be connected until that backend is replaced and validated for the actual drivers, interlocks and E-stop circuit.

## Repository structure

```text
firmware/
  esp32-gateway/          ESP-IDF gateway + embedded UI image
  stm32-controller/       STM32G474CEU6 + FreeRTOS controller
  legacy/esp32-arduino/   sanitized historical prototype
shared/
  controller-protocol/    platform-independent C protocol + host tests
web/                      Vue 3 development UI
.github/workflows/        frontend, ESP-IDF, STM32 and protocol CI
tools/                    local STM32 build helper
```

## Controller protocol v1

Frame:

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

Messages implemented: `PING`, `PONG`, `GET_STATUS`, `STATUS`, `LOAD_RECIPE`, `START_BATCH`, `PAUSE_BATCH`, `RESUME_BATCH`, `ABORT_BATCH`, `ACK`, `NACK`, and `FAULT`.

No C struct is transmitted directly. Serialization is explicit and little-endian.

## Reference wiring

```text
ESP32 GPIO17 (TX)  -> STM32 PA3 / USART2_RX
ESP32 GPIO16 (RX)  <- STM32 PA2 / USART2_TX
GND                --- GND
```

Use 3.3 V TTL only. Default baud rate: 115200, 8 data bits, no parity, 1 stop bit.

## ESP32

Target: classic ESP32, ESP-IDF v6.0.2.

The gateway starts a local access point named `MixerController` by default and serves the embedded UI at:

```text
http://192.168.4.1/
```

Default demo password: `mixer-demo`. Change it with `idf.py menuconfig` before deployment.

Build:

```powershell
cd firmware/esp32-gateway
idf.py set-target esp32
idf.py build
idf.py size
```

The build also generates the `www` SPIFFS image, and `idf.py flash` flashes it together with the application.

## STM32

Target: STM32G474CEU6, HSI16 + PLL, 170 MHz, FreeRTOS/CMSIS-RTOS v2.

On Windows, use the local staging/build script:

```powershell
.\tools\build-stm32.ps1
```

The application layer lives in `firmware/stm32-controller/App/`, outside the CubeMX-generated source areas.

## Host protocol tests

```bash
cmake -S shared/controller-protocol -B build/protocol -G Ninja
cmake --build build/protocol
ctest --test-dir build/protocol --output-on-failure
```

## HTTP API

- `GET /api/health`
- `GET /api/status`
- `POST /api/recipe?id=<id>&duration_ms=<ms>&ch1=<0..1000>...&ch6=<0..1000>`
- `POST /api/batch/start?id=<recipe_id>`
- `POST /api/batch/pause`
- `POST /api/batch/resume`
- `POST /api/batch/abort`

Channel values are permille (`0..1000`) in the API/protocol; the UI presents them as percentages.

## Validation boundary

This repository demonstrates the firmware architecture and software control path. Hardware runtime behavior is not claimed without the target boards, actual motor/drive electronics, sensors, physical interlocks and E-stop circuit.
