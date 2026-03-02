#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

typedef struct {
    int64_t timestamp_us;       
    float sensor_data[3];      
    uint32_t sequence_num;      
} sensor_sample_t;

typedef struct {
    sensor_sample_t sample;
    float processed_value;     
} processed_data_t;

typedef struct {
    int64_t min_jitter_us;
    int64_t max_jitter_us;
    int64_t avg_jitter_us;
    uint32_t samples_dropped;
    uint32_t sd_write_errors;
} system_stats_t;

#endif
