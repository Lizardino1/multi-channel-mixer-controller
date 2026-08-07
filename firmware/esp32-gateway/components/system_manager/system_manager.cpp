#include "system_manager.hpp"

#include <cstring>

#include "controller_link.hpp"
#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "web_api.hpp"

namespace {
constexpr char kTag[] = "system_manager";
}

esp_err_t SystemManager::initialize_nvs() noexcept
{
    esp_err_t result = nvs_flash_init();
    if ((result == ESP_ERR_NVS_NO_FREE_PAGES) || (result == ESP_ERR_NVS_NEW_VERSION_FOUND)) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), kTag, "NVS erase failed");
        result = nvs_flash_init();
    }
    return result;
}

esp_err_t SystemManager::initialize_wifi_ap() noexcept
{
    ESP_RETURN_ON_ERROR(esp_netif_init(), kTag, "esp_netif_init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), kTag, "event loop init failed");
    if (esp_netif_create_default_wifi_ap() == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&init_config), kTag, "esp_wifi_init failed");

    wifi_config_t wifi_config{};
    auto& ap = wifi_config.ap;
    std::strncpy(reinterpret_cast<char*>(ap.ssid), CONFIG_MIXER_AP_SSID, sizeof(ap.ssid) - 1u);
    std::strncpy(reinterpret_cast<char*>(ap.password), CONFIG_MIXER_AP_PASSWORD, sizeof(ap.password) - 1u);
    ap.ssid_len = std::strlen(CONFIG_MIXER_AP_SSID);
    ap.channel = CONFIG_MIXER_AP_CHANNEL;
    ap.max_connection = 4;
    ap.authmode = std::strlen(CONFIG_MIXER_AP_PASSWORD) >= 8u ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    ap.pmf_cfg.required = false;

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP), kTag, "esp_wifi_set_mode failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &wifi_config), kTag, "esp_wifi_set_config failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), kTag, "esp_wifi_start failed");

    ESP_LOGI(kTag, "Wi-Fi AP ready: SSID=%s channel=%d", CONFIG_MIXER_AP_SSID, CONFIG_MIXER_AP_CHANNEL);
    return ESP_OK;
}

esp_err_t SystemManager::initialize() noexcept
{
    const esp_app_desc_t* app = esp_app_get_description();

    ESP_LOGI(kTag, "Project: %s", app->project_name);
    ESP_LOGI(kTag, "Version: %s", app->version);
    ESP_LOGI(kTag, "ESP-IDF: %s", esp_get_idf_version());

    ESP_RETURN_ON_ERROR(initialize_nvs(), kTag, "NVS initialization failed");
    ESP_RETURN_ON_ERROR(initialize_wifi_ap(), kTag, "Wi-Fi AP initialization failed");

    static ControllerLink controller;
    ESP_RETURN_ON_ERROR(controller.initialize(), kTag, "controller link initialization failed");

    static WebApi web_api(controller);
    ESP_RETURN_ON_ERROR(web_api.initialize(), kTag, "web API initialization failed");

    ESP_LOGI(kTag, "Gateway initialized. Open http://192.168.4.1/");
    return ESP_OK;
}
