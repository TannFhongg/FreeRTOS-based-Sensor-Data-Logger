#include "hardware_timer.h"
#include "config.h"
#include "driver/timer.h"
#include "esp_log.h"

static const char *TAG = "HW_TIMER";
static SemaphoreHandle_t timer_semaphore = NULL;


static bool IRAM_ATTR timer_isr_callback(void *args)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    // Give semaphore to wake sensor task (ISR-safe)
    xSemaphoreGiveFromISR(timer_semaphore, &xHigherPriorityTaskWoken);
    
    // Return whether need  yield to higher priority task
    return xHigherPriorityTaskWoken == pdTRUE;
}

esp_err_t hardware_timer_init(SemaphoreHandle_t semaphore)
{
    timer_semaphore = semaphore;
    
    timer_config_t config = {
        .divider = TIMER_DIVIDER,
        .counter_dir = TIMER_COUNT_UP,
        .counter_en = TIMER_PAUSE,
        .alarm_en = TIMER_ALARM_EN,
        .auto_reload = TIMER_AUTORELOAD_EN,
    };
    
    ESP_ERROR_CHECK(timer_init(TIMER_GROUP_0, TIMER_0, &config));
    ESP_ERROR_CHECK(timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0));
    ESP_ERROR_CHECK(timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, TIMER_INTERVAL_US));
    ESP_ERROR_CHECK(timer_enable_intr(TIMER_GROUP_0, TIMER_0));
    
    // Register ISR callback
    ESP_ERROR_CHECK(timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, timer_isr_callback, NULL, 0));
    
    ESP_LOGI(TAG, "Hardware timer configured: %d Hz", SAMPLE_RATE_HZ);
    return ESP_OK;
}

esp_err_t hardware_timer_start(void)
{
    return timer_start(TIMER_GROUP_0, TIMER_0);
}

esp_err_t hardware_timer_sto