# STM32 Controller

Target: STM32G474CEU6, Cortex-M4F at 170 MHz, FreeRTOS/CMSIS-RTOS v2.

The application layer lives in `App/` and is kept outside the STM32CubeMX-generated areas. It implements:

- binary controller protocol v1;
- deterministic recipe state machine (`IDLE`, `READY`, `RUNNING`, `PAUSED`, `COMPLETE`, `FAULT`);
- recipe validation for six channels;
- communication-loss fail-safe;
- UART transport at 115200 8N1;
- explicit actuator abstraction.

## UART reference mapping

- STM32 USART2 TX: PA2
- STM32 USART2 RX: PA3
- 3.3 V TTL, common ground

## Actuator boundary

The electrical motor/driver interface was never specified. `controller_outputs.c` therefore keeps a safe no-output backend while preserving validated logical setpoints and all process/state behavior. Do not connect production actuators until this backend is replaced with hardware-specific PWM/driver code and validated on the actual machine.

## Build

From the repository root on Windows:

```powershell
.\tools\build-stm32.ps1
```
