#ifndef I2C_SENSOR_H
#define I2C_SENSOR_H

#include "esp_err.h"

esp_err_t i2c_sensor_init(void);
esp_err_t i2c_sensor_read(float *data);
esp_err_t i2c_sensor_deinit(void);

#endif
