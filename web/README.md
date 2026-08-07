# Vue development UI

Vue 3 development interface for the mixer controller HTTP API.

The embedded ESP32 image also contains a dependency-free runtime UI under `firmware/esp32-gateway/www/`, so the firmware build does not require Node.js.

Local development:

```bash
npm ci
npm run serve
```

The dev server proxies `/api` to `http://192.168.4.1` by default. Override it with `VUE_APP_DEV_GATEWAY` when necessary.

Production Vue build:

```bash
npm run build
```
