#pragma once

#include "esp_err.h"

class SystemManager final {
public:
    esp_err_t initialize() noexcept;
};
