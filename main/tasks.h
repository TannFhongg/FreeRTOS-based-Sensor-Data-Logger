#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

typedef struct {
    SemaphoreHandle_t sensor_semaphore;
    QueueHandle_t sensor_queue;
    QueueHandle_t sd_queue;
} task_handles_t;

void sensor_task(void *pvParameters);
void processing_task(void *pvParameters);
void sd_logging_task(void *pvParameters);
void monitor_task(void *pvParameters);

#endif 
