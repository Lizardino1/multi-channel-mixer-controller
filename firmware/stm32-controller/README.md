# STM32 Process Controller

Firmware for the deterministic process-control side of the multi-channel
mixer controller.

## Target

- Reference board: WeAct Studio STM32G4 Core Board
- MCU: STM32G474CEU6
- Core: Arm Cortex-M4F
- Flash: 512 KB
- SRAM: 128 KB
- Toolchain: GNU Tools for STM32
- Build system: CMake and Ninja
- RTOS: FreeRTOS with CMSIS-RTOS v2

## Architecture role

The STM32 controller is the authority for:

- process state machine;
- recipe execution;
- channel control;
- timing;
- interlocks;
- fault handling;
- watchdog supervision;
- command validation;
- safe-state behavior.

The ESP32 gateway handles connectivity and user-interface services. Commands
received through the gateway must be validated and acknowledged by the STM32
controller before they are considered executed.

## Clock configuration

- Source: internal HSI16 oscillator
- PLL: `16 MHz / 4 * 85 / 2`
- SYSCLK: 170 MHz
- HCLK: 170 MHz
- APB1: 170 MHz
- APB2: 170 MHz
- HAL timebase: TIM6
- RTOS tick: SysTick
