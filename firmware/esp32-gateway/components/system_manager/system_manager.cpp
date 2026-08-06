#include "system_manager.hpp"

#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"

namespace {
constexpr char kTag[] = "system_manager";
}

esp_err_t SystemManager::initialize() noexcept
{
    const esp_app_desc_t* app = esp_app_get_description();

    ESP_LOGI(kTag, "Project: %s", app->project_name);
    ESP_LOGI(kTag, "Version: %s", app->version);
    ESP_LOGI(kTag, "ESP-IDF: %s", esp_get_idf_version());
    ESP_LOGI(kTag, "System manager initialized");

    return ESP_OK;
}
