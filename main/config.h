#ifndef CONFIG_H
#define CONFIG_H

#include "driver/i2c.h"
#include "driver/timer.h"

        //Timing Configuration 
#define SAMPLE_RATE_HZ          100
#define TIMER_DIVIDER           80      // 80 MHz / 80 = 1 MHz 
#define TIMER_INTERVAL_US       (1000000 / SAMPLE_RATE_HZ)
#define MAX_JITTER_US           5000    // 5 ms jitter 

//Task Priorities 
#define SENSOR_TASK_PRIORITY    5
#define PROCESS_TASK_PRIORITY   3
#define SD_TASK_PRIORITY        2
#define MONITOR_TASK_PRIORITY   1

// Stack Sizes 
#define SENSOR_TASK_STACK       4096
#define PROCESS_TASK_STACK      4096
#define SD_TASK_STACK           8192
#define MONITOR_TASK_STACK      3072

// Queue Sizes
#define SENSOR_QUEUE_SIZE       20
#define SD_QUEUE_SIZE           50
#define SD_BUFFER_SIZE          100     // Batch write every 100 samples

// I2C Configuration 
#define I2C_MASTER_NUM          I2C_NUM_0
#define I2C_MASTER_SDA_IO       21
#define I2C_MASTER_SCL_IO       22
#define I2C_MASTER_FREQ_HZ      400000
#define I2C_MASTER_TIMEOUT_MS   1000

// SPI/SD Configuration
#define SD_MISO_PIN             19
#define SD_MOSI_PIN             23
#define SD_CLK_PIN              18
#define SD_CS_PIN               5

#endif // 
