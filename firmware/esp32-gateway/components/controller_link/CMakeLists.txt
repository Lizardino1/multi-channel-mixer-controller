idf_component_register(
    SRCS "controller_link.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_common mixer_protocol
    PRIV_REQUIRES esp_driver_uart freertos log
)
