# ESP32 Gateway

ESP-IDF gateway for the multi-channel mixer controller.

## Current scope

This bootstrap only initializes logging and the application-level `SystemManager` component. It does not control GPIOs, motors, recipes, Wi-Fi, or the STM32 link yet.

## Local build

Open an ESP-IDF terminal and run:

```powershell
cd firmware/esp32-gateway
idf.py set-target esp32
idf.py build
idf.py size
```
