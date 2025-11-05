idf_component_register(SRCS "main.c" "mpu6050.c"
                    INCLUDE_DIRS "."
                    REQUIRES esp_websocket_client nvs_flash esp_wifi esp_event driver)
