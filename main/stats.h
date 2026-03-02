#ifndef STATS_H
#define STATS_H

#include "types.h"

void stats_init(void);
void stats_update_jitter(int64_t jitter_us);
void stats_increment_dropped(void);
void stats_increment_sd_errors(void);
system_stats_t* stats_get(void);
uint32_t stats_get_sample_count(void);
uint32_t stats_increment_sample_count(void);
int64_t stats_get_last_sample_time(void);
void stats_set_last_sample_time(int64_t time_us);

#endif 
