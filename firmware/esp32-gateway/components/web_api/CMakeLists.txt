idf_component_register(
    SRCS "web_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_common controller_link
    PRIV_REQUIRES esp_http_server spiffs log
)

spiffs_create_partition_image(www "${CMAKE_CURRENT_LIST_DIR}/../../www" FLASH_IN_PROJECT)
