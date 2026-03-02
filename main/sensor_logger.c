#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_log.h"

#include "config.h"
#include "types.h"
#include "hardware_timer.h"
#include "i2c_sensor.h"
#include "sd_card.h"
#include "tasks.h"
#include "stats.h"

static const char *TAG = "SENSOR_LOGGER";


extern void tasks_set_log_file(FILE *file);

void app_main(void)
{
    ESP_LOGI(TAG, "=== FreeRTOS Sensor Data Logger ===");
    ESP_LOGI(TAG, "Sample Rate: %d Hz, Jitter Tolerance: %d us", 
             SAMPLE_RATE_HZ, MAX_JITTER_US);
    
   
    stats_init();
    
    task_handles_t handles;
    handles.sensor_semaphore = xSemaphoreCreateBinary();
    handles.sensor_queue = xQueueCreate(SENSOR_QUEUE_SIZE, sizeof(sensor_sample_t));
    handles.sd_queue = xQueueCreate(SD_QUEUE_SIZE, sizeof(processed_data_t));
    
    if (handles.sensor_semaphore == NULL || handles.sensor_queue == NULL || handles.sd_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create synchronization primitives");
        return;
    }
    
    // Initialize I2C
    if (i2c_sensor_init() != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed");
        return;
    }
    
    // Initialize SD card
    if (sd_card_init() != ESP_OK) {
        ESP_LOGE(TAG, "SD card initialization failed");
        return;
    }
 
    FILE *log_file = NULL;
    if (sd_card_open_log_file(&log_file) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open log file");
        return;
    }
    tasks_set_log_file(log_file);
    
   
    xTaskCreate(sensor_task, "sensor", SENSOR_TASK_STACK, &handles, SENSOR_TASK_PRIORITY, NULL);
    xTaskCreate(processing_task, "process", PROCESS_TASK_STACK, &handles, PROCESS_TASK_PRIORITY, NULL);
    xTaskCreate(sd_logging_task, "sd_log", SD_TASK_STACK, &handles, SD_TASK_PRIORITY, NULL);
    xTaskCreate(monitor_task, "monitor", MONITOR_TASK_STACK, NULL, MONITOR_TASK_PRIORITY, NULL);
    
    ESP_LOGI(TAG, "All tasks created");
    
    // Initializ and start hardware timer
    hardware_timer_init(handles.sensor_semaphore);
    hardware_timer_start();
    
    ESP_LOGI(TAG, "System running - logging started");
}
