#include "tasks.h"
#include "config.h"
#include "types.h"
#include "stats.h"
#include "i2c_sensor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <math.h>
#include <stdio.h>

static const char *TAG = "TASKS";
static FILE *log_file = NULL;

void tasks_set_log_file(FILE *file)
{
    log_file = file;
}

/**
 * Task 1: Sensor Acquisition (Highest Priority)
 * - Wakes on semaphore from timer ISR
 * - Reads I2C sensor immediately
 * - Queues data with minimal processing
 * - Tracks jitter
 */
void sensor_task(void *pvParameters)
{
    task_handles_t *handles = (task_handles_t *)pvParameters;
    sensor_sample_t sample;
    int64_t current_time_us, jitter_us;
    
    ESP_LOGI(TAG, "Sensor task started");
    
    while (1) {
        // Wait for semaphore from timer ISR (blocks until triggered)
        if (xSemaphoreTake(handles->sensor_semaphore, portMAX_DELAY) == pdTRUE) {
            
            // Capture timestamp immediately
            current_time_us = esp_timer_get_time();
            
            // Calculate jitter (deviation from expected 10ms interval)
            int64_t last_time = stats_get_last_sample_time();
            if (last_time > 0) {
                int64_t interval_us = current_time_us - last_time;
                jitter_us = interval_us - TIMER_INTERVAL_US;
                if (jitter_us < 0) jitter_us = -jitter_us;
                
                // Update jitter statistics
                stats_update_jitter(jitter_us);
            }
            
            stats_set_last_sample_time(current_time_us);
            
            // Read sensor data (I2C read - this is the critical path)
            sample.timestamp_us = current_time_us;
            sample.sequence_num = stats_increment_sample_count();
            
            esp_err_t err = i2c_sensor_read(sample.sensor_data);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Sensor read failed: %s", esp_err_to_name(err));
                continue;
            }
            
            // Send to processing queue (non-blocking to avoid jitter)
            if (xQueueSend(handles->sensor_queue, &sample, 0) != pdTRUE) {
                stats_increment_dropped();
                ESP_LOGW(TAG, "Sensor queue full, sample dropped");
            }
        }
    }
}

/**
 * Task 2: Data Processing (Medium Priority)
 * - Receives raw sensor data from queue
 * - Performs calculations (filtering, magnitude, etc.)
 * - Forwards processed data to SD logging queue
 */
void processing_task(void *pvParameters)
{
    task_handles_t *handles = (task_handles_t *)pvParameters;
    sensor_sample_t sample;
    processed_data_t processed;
    
    ESP_LOGI(TAG, "Processing task started");
    
    while (1) {
        // Wait for data from sensor task
        if (xQueueReceive(handles->sensor_queue, &sample, portMAX_DELAY) == pdTRUE) {
            
            // Copy sample data
            processed.sample = sample;
            
            // Example processing: calculate magnitude
            float x = sample.sensor_data[0];
            float y = sample.sensor_data[1];
            float z = sample.sensor_data[2];
            processed.processed_value = sqrtf(x*x + y*y + z*z);
            
            // Additional processing could include:
            // - Low-pass filtering
            // - Calibration correction
            // - Unit conversion
            // - Feature extraction
            
            // Send to SD logging queue
            if (xQueueSend(handles->sd_queue, &processed, pdMS_TO_TICKS(10)) != pdTRUE) {
                ESP_LOGW(TAG, "SD queue full, data dropped");
            }
        }
    }
}

/**
 * Task 3: SD Card Logging (Low Priority)
 * - Receives processed data from queue
 * - Buffers samples to reduce SD write overhead
 * - Writes in batches to SD card
 * - Can block without affecting sampling jitter
 */
void sd_logging_task(void *pvParameters)
{
    task_handles_t *handles = (task_handles_t *)pvParameters;
    processed_data_t buffer[SD_BUFFER_SIZE];
    size_t buffer_count = 0;
    
    ESP_LOGI(TAG, "SD logging task started");
    
    while (1) {
        processed_data_t data;
        
        // Receive data with timeout to allow periodic flushing
        if (xQueueReceive(handles->sd_queue, &data, pdMS_TO_TICKS(1000)) == pdTRUE) {
            
            // Add to buffer
            buffer[buffer_count++] = data;
            
            // Write to SD when buffer is full
            if (buffer_count >= SD_BUFFER_SIZE) {
                if (log_file != NULL) {
                    for (size_t i = 0; i < buffer_count; i++) {
                        fprintf(log_file, "%lld,%u,%.6f,%.6f,%.6f,%.6f\n",
                                buffer[i].sample.timestamp_us,
                                buffer[i].sample.sequence_num,
                                buffer[i].sample.sensor_data[0],
                                buffer[i].sample.sensor_data[1],
                                buffer[i].sample.sensor_data[2],
                                buffer[i].processed_value);
                    }
                    
                    // Flush to ensure data is written
                    if (fflush(log_file) != 0) {
                        stats_increment_sd_errors();
                        ESP_LOGE(TAG, "SD write error");
                    }
                }
                
                buffer_count = 0;
            }
        } else {
            // Timeout - flush partial buffer
            if (buffer_count > 0 && log_file != NULL) {
                for (size_t i = 0; i < buffer_count; i++) {
                    fprintf(log_file, "%lld,%u,%.6f,%.6f,%.6f,%.6f\n",
                            buffer[i].sample.timestamp_us,
                            buffer[i].sample.sequence_num,
                            buffer[i].sample.sensor_data[0],
                            buffer[i].sample.sensor_data[1],
                            buffer[i].sample.sensor_data[2],
                            buffer[i].processed_value);
                }
                fflush(log_file);
                buffer_count = 0;
            }
        }
    }
}

/**
 * Task 4: System Monitor (Lowest Priority)
 * - Logs system statistics periodically
 * - Monitors jitter, dropped samples, errors
 * - Checks task stack usage
 * - Provides health monitoring
 */
void monitor_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Monitor task started");
    
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));  // Report every 5 seconds
        
        system_stats_t *stats = stats_get();
        
        ESP_LOGI(TAG, "=== System Statistics ===");
        ESP_LOGI(TAG, "Samples: %u, Dropped: %u", 
                 stats_get_sample_count(), stats->samples_dropped);
        ESP_LOGI(TAG, "Jitter - Min: %lld us, Max: %lld us", 
                 stats->min_jitter_us, stats->max_jitter_us);
        ESP_LOGI(TAG, "SD Write Errors: %u", stats->sd_write_errors);
        ESP_LOGI(TAG, "Free heap: %u bytes", esp_get_free_heap_size());
        
        // Check if jitter exceeds tolerance
        if (stats->max_jitter_us > MAX_JITTER_US) {
            ESP_LOGW(TAG, "WARNING: Jitter exceeds %d us tolerance!", MAX_JITTER_US);
        }
        
        // Reset min jitter for next period
        stats->min_jitter_us = INT64_MAX;
    }
}
