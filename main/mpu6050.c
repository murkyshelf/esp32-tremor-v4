#include "mpu6050.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "MPU6050";

// I2C write function
static esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data)
{
    uint8_t write_buf[2] = {reg_addr, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, MPU6050_ADDR, write_buf, sizeof(write_buf), 
                                      I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// I2C read function
static esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, MPU6050_ADDR, &reg_addr, 1, data, len,
                                        I2C_MASTER_TIMEOUT_MS / portTICK_PERIOD_MS);
}

// Initialize I2C and MPU6050
esp_err_t mpu6050_init(void)
{
    esp_err_t ret;
    
    // Configure I2C
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    
    ret = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C param config failed");
        return ret;
    }
    
    ret = i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE, 
                            I2C_MASTER_TX_BUF_DISABLE, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed");
        return ret;
    }
    
    // Wake up MPU6050 (reset sleep bit)
    ret = mpu6050_write_byte(MPU6050_REG_PWR_MGMT_1, 0x00);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to wake up MPU6050");
        return ret;
    }
    
    vTaskDelay(100 / portTICK_PERIOD_MS);
    
    // Set sample rate divider to 1kHz / (1 + 9) = 100Hz
    ret = mpu6050_write_byte(MPU6050_REG_SMPLRT_DIV, 0x09);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set sample rate");
        return ret;
    }
    
    // Configure DLPF (Digital Low Pass Filter) - 44Hz bandwidth
    ret = mpu6050_write_byte(MPU6050_REG_CONFIG, 0x03);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure DLPF");
        return ret;
    }
    
    // Configure accelerometer (±4g for better sensitivity)
    ret = mpu6050_write_byte(MPU6050_REG_ACCEL_CONFIG, 0x08);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure accelerometer");
        return ret;
    }
    
    // Configure gyroscope (±500°/s)
    ret = mpu6050_write_byte(MPU6050_REG_GYRO_CONFIG, 0x08);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure gyroscope");
        return ret;
    }
    
    ESP_LOGI(TAG, "MPU6050 initialized successfully");
    return ESP_OK;
}

// Test connection by reading WHO_AM_I register
esp_err_t mpu6050_test_connection(void)
{
    uint8_t who_am_i;
    esp_err_t ret = mpu6050_read_bytes(MPU6050_REG_WHO_AM_I, &who_am_i, 1);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read WHO_AM_I register");
        return ret;
    }
    
    ESP_LOGI(TAG, "WHO_AM_I: 0x%02X (expected 0x68)", who_am_i);
    
    if (who_am_i == 0x68) {
        ESP_LOGI(TAG, "MPU6050 connection test passed");
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "MPU6050 connection test failed");
        return ESP_FAIL;
    }
}

// Read all sensor data
esp_err_t mpu6050_read_data(mpu6050_data_t *data)
{
    uint8_t buffer[14];
    esp_err_t ret = mpu6050_read_bytes(MPU6050_REG_ACCEL_XOUT_H, buffer, 14);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read sensor data");
        return ret;
    }
    
    // Combine high and low bytes
    data->accel_x = (int16_t)((buffer[0] << 8) | buffer[1]);
    data->accel_y = (int16_t)((buffer[2] << 8) | buffer[3]);
    data->accel_z = (int16_t)((buffer[4] << 8) | buffer[5]);
    data->temp = (int16_t)((buffer[6] << 8) | buffer[7]);
    data->gyro_x = (int16_t)((buffer[8] << 8) | buffer[9]);
    data->gyro_y = (int16_t)((buffer[10] << 8) | buffer[11]);
    data->gyro_z = (int16_t)((buffer[12] << 8) | buffer[13]);
    
    return ESP_OK;
}

// Convert raw data to physical units
void mpu6050_convert_data(mpu6050_data_t *raw_data, float *accel_g, float *gyro_dps, float *temp_c)
{
    // Convert accelerometer data to g (±4g range, 8192 LSB/g)
    accel_g[0] = raw_data->accel_x / 8192.0f;
    accel_g[1] = raw_data->accel_y / 8192.0f;
    accel_g[2] = raw_data->accel_z / 8192.0f;
    
    // Convert gyroscope data to degrees/second (±500°/s range, 65.5 LSB/°/s)
    gyro_dps[0] = raw_data->gyro_x / 65.5f;
    gyro_dps[1] = raw_data->gyro_y / 65.5f;
    gyro_dps[2] = raw_data->gyro_z / 65.5f;
    
    // Convert temperature data to Celsius
    *temp_c = (raw_data->temp / 340.0f) + 36.53f;
}
