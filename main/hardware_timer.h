

#ifndef HARDWARE_TIMER_H
#define HARDWARE_TIMER_H

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

esp_err_t hardware_timer_init(SemaphoreHandle_t semaphore);
esp_err_t hardware_timer_start(void);
esp_err_t hardware_timer_stop(void);

#endif 
