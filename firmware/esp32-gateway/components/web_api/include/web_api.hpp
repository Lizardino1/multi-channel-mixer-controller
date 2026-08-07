#pragma once

#include "esp_err.h"

class ControllerLink;

class WebApi final {
public:
    explicit WebApi(ControllerLink& controller) noexcept;
    esp_err_t initialize() noexcept;

private:
    ControllerLink& controller_;
    void* server_{nullptr};
};
