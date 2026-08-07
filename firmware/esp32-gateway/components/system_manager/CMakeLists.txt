idf_component_register(
    SRCS "system_manager.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_common
    PRIV_REQUIRES
        esp_app_format
        esp_system
        esp_event
        esp_netif
        esp_wifi
        nvs_flash
        controller_link
        web_api
        log
)
