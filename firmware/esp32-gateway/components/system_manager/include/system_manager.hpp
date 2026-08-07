#pragma once

#include "esp_err.h"

class SystemManager final {
public:
    esp_err_t initialize() noexcept;

private:
    esp_err_t initialize_nvs() noexcept;
    esp_err_t initialize_wifi_ap() noexcept;
};
