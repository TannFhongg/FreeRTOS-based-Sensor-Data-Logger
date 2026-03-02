
#include "i2c_sensor.h"
#include "config.h"
#include "driver/i2c.h"
#include "esp_log.h"

static const char *TAG = "I2C_SENSOR";

esp_err_t i2c_sensor_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C config failed: %s", esp_err_to_name(err));
        return err;
    }
    
    err = i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "I2C initialized successfully");
    return ESP_OK;
}


esp_err_t i2c_sensor_read(float *data)
{
   
    uint8_t sensor_addr = 0x68;  /
    uint8_t reg_addr = 0x3B;     
    uint8_t buffer[6];
    
    esp_err_t err = i2c_master_write_read_device(
        I2C_MASTER_NUM,
        sensor_addr,
        &reg_addr,
        1,
        buffer,
        sizeof(buffer),
        pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS)
    );
    
    if (err == ESP_OK) {
        // Convert raw data to float 
        data[0] = (int16_t)((buffer[0] << 8) | buffer[1]) / 16384.0f;
        data[1] = (int16_t)((buffer[2] << 8) | buffer[3]) / 16384.0f;
        data[2] = (int16_t)((buffer[4] << 8) | buffer[5]) / 16384.0f;
    }
    
    return err;
}

esp_err_t i2c_sensor_deinit(void)
{
    return i2c_driver_delete(I2C_MASTER_NUM);
}
