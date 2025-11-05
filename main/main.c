#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_websocket_client.h"
#include "mpu6050.h"

static const char *TAG = "MAIN";

// WiFi credentials from menuconfig
#define WIFI_SSID      CONFIG_WIFI_SSID
#define WIFI_PASSWORD  CONFIG_WIFI_PASSWORD
#define SERVER_URI     CONFIG_WEBSOCKET_URI

// FreeRTOS event group to signal when we are connected
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;
#define MAX_RETRY 5

static esp_websocket_client_handle_t ws_client = NULL;

// WiFi event handler
static void event_handler(void* arg, esp_event_base_t event_base,
                         int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < MAX_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "Retry to connect to the AP");
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG, "Connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

// Initialize WiFi
void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished.");

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to AP SSID:%s", WIFI_SSID);
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG, "Failed to connect to SSID:%s", WIFI_SSID);
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
    }
}

// WebSocket event handler
static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    switch (event_id) {
    case WEBSOCKET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "✅ WEBSOCKET_EVENT_CONNECTED - Ready to send data!");
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "❌ WEBSOCKET_EVENT_DISCONNECTED - Attempting to reconnect...");
        break;
    case WEBSOCKET_EVENT_DATA:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DATA");
        ESP_LOGI(TAG, "Received: %.*s", data->data_len, (char *)data->data_ptr);
        break;
    case WEBSOCKET_EVENT_ERROR:
        ESP_LOGE(TAG, "⚠️  WEBSOCKET_EVENT_ERROR - Connection issue detected");
        break;
    }
}

// Initialize WebSocket client
void websocket_app_start(void)
{
    esp_websocket_client_config_t websocket_cfg = {
        .uri = SERVER_URI,
        .reconnect_timeout_ms = 10000,
        .network_timeout_ms = 10000,
    };

    ESP_LOGI(TAG, "Connecting to %s...", websocket_cfg.uri);

    ws_client = esp_websocket_client_init(&websocket_cfg);
    esp_websocket_register_events(ws_client, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)ws_client);

    esp_websocket_client_start(ws_client);
}

// Task to read MPU6050 and send data via WebSocket
void mpu6050_task(void *pvParameters)
{
    mpu6050_data_t sensor_data;
    float accel_g[3];
    float gyro_dps[3];
    float temp_c;
    char json_buffer[256];
    uint32_t timestamp = 0;
    uint32_t log_counter = 0;

    ESP_LOGI(TAG, "Starting MPU6050 data streaming...");

    while (1) {
        // Read sensor data
        if (mpu6050_read_data(&sensor_data) == ESP_OK) {
            // Convert raw data to physical units
            mpu6050_convert_data(&sensor_data, accel_g, gyro_dps, &temp_c);

            // Log data every 25 samples (every 0.5 seconds at 50Hz)
            if (log_counter % 25 == 0) {
                ESP_LOGI(TAG, "MPU6050 Data #%lu:", timestamp);
                ESP_LOGI(TAG, "  Accel: X=%.3f g, Y=%.3f g, Z=%.3f g", accel_g[0], accel_g[1], accel_g[2]);
                ESP_LOGI(TAG, "  Gyro:  X=%.2f °/s, Y=%.2f °/s, Z=%.2f °/s", gyro_dps[0], gyro_dps[1], gyro_dps[2]);
                ESP_LOGI(TAG, "  Temp:  %.2f °C", temp_c);
                ESP_LOGI(TAG, "  Raw:   AX=%d, AY=%d, AZ=%d, GX=%d, GY=%d, GZ=%d", 
                         sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z,
                         sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z);
            }
            log_counter++;

            // Create JSON message with both raw and converted data
            int len = snprintf(json_buffer, sizeof(json_buffer),
                "{\"timestamp\":%lu,"
                "\"accel\":{\"x\":%.4f,\"y\":%.4f,\"z\":%.4f},"
                "\"gyro\":{\"x\":%.4f,\"y\":%.4f,\"z\":%.4f},"
                "\"temp\":%.2f,"
                "\"raw\":{\"ax\":%d,\"ay\":%d,\"az\":%d,\"gx\":%d,\"gy\":%d,\"gz\":%d}}",
                timestamp++,
                accel_g[0], accel_g[1], accel_g[2],
                gyro_dps[0], gyro_dps[1], gyro_dps[2],
                temp_c,
                sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z,
                sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z);

            // Send data via WebSocket
            if (ws_client != NULL && esp_websocket_client_is_connected(ws_client)) {
                int ret = esp_websocket_client_send_text(ws_client, json_buffer, len, portMAX_DELAY);
                if (ret < 0) {
                    ESP_LOGE(TAG, "Failed to send data via WebSocket, error: %d", ret);
                } else if (log_counter % 25 == 0) {
                    ESP_LOGI(TAG, "  -> Sent %d bytes to server", ret);
                }
            } else {
                if (log_counter % 25 == 0) {
                    ESP_LOGW(TAG, "WebSocket not connected, data not sent");
                }
            }
        } else {
            ESP_LOGE(TAG, "Failed to read MPU6050 data");
        }

        // Sample rate: 50Hz (20ms delay)
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "MPU6050 WebSocket Client Starting...");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize MPU6050
    ret = mpu6050_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MPU6050 initialization failed");
        return;
    }

    // Test MPU6050 connection
    ret = mpu6050_test_connection();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MPU6050 connection test failed");
        return;
    }

    // Initialize WiFi
    ESP_LOGI(TAG, "Connecting to WiFi...");
    wifi_init_sta();

    // Initialize WebSocket
    websocket_app_start();

    // Wait for WebSocket to connect
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Create task to read MPU6050 and send data
    xTaskCreate(mpu6050_task, "mpu6050_task", 4096, NULL, 5, NULL);
}
