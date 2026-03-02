#include "stats.h"
#include <stdint.h>

static volatile uint32_t sample_counter = 0;
static volatile int64_t last_sample_time_us = 0;
static system_stats_t stats;

void stats_init(void)
{
    stats.min_jitter_us = INT64_MAX;
    stats.max_jitter_us = 0;
    stats.avg_jitter_us = 0;
    stats.samples_dropped = 0;
    stats.sd_write_errors = 0;
    sample_counter = 0;
    last_sample_time_us = 0;
}

void stats_update_jitter(int64_t jitter_us)
{
    if (jitter_us < stats.min_jitter_us) {
        stats.min_jitter_us = jitter_us;
    }
    if (jitter_us > stats.max_jitter_us) {
        stats.max_jitter_us = jitter_us;
    }
}

void stats_increment_dropped(void)
{
    stats.samples_dropped++;
}

void stats_increment_sd_errors(void)
{
    stats.sd_write_errors++;
}

system_stats_t* stats_get(void)
{
    return &stats;
}

uint32_t stats_get_sample_count(void)
{
    return sample_counter;
}

uint32_t stats_increment_sample_count(void)
{
    return sample_counter++;
}

int64_t stats_get_last_sample_time(void)
{
    return last_sample_time_us;
}

void stats_set_last_sample_time(int64_t time_us)
{
    last_sample_time_us = time_us;
}
