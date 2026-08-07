# ESP32 Gateway

ESP-IDF v6.0.2 gateway for the multi-channel mixer controller.

Implemented scope:

- Wi-Fi SoftAP (`MixerController` by default);
- embedded web UI served from SPIFFS;
- REST-style HTTP API;
- UART 3.3 V link to STM32;
- shared binary protocol v1;
- recipe/status/batch command translation;
- no direct motor control on the ESP32.

## UART reference mapping

- ESP32 TX: GPIO17 -> STM32 PA3 (RX)
- ESP32 RX: GPIO16 <- STM32 PA2 (TX)
- 115200 8N1, 3.3 V TTL, common ground

Settings can be changed with `idf.py menuconfig` under **Mixer Gateway**.

## Build

The embedded runtime UI is dependency-free and stored in `www/`, so the gateway firmware does not require Node.js to build:

```powershell
cd firmware\esp32-gateway
idf.py set-target esp32
idf.py build
idf.py size
```

`idf.py flash` also flashes the generated `www` SPIFFS image. The separate `web/` Vue project is kept as a development UI and CI artifact.
