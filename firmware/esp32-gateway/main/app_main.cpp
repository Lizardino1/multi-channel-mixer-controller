#include "esp_err.h"
#include "esp_log.h"

#include "system_manager.hpp"

namespace {
constexpr char kTag[] = "app_main";
}

extern "C" void app_main(void)
{
    static SystemManager system_manager;

    const esp_err_t result = system_manager.initialize();
    if (result != ESP_OK) {
        ESP_LOGE(kTag, "System initialization failed: %s", esp_err_to_name(result));
        return;
    }

    ESP_LOGI(kTag, "ESP32 gateway bootstrap completed");
}
