#ifndef SD_CARD_H
#define SD_CARD_H

#include "esp_err.h"
#include <stdio.h>

esp_err_t sd_card_init(void);
esp_err_t sd_card_open_log_file(FILE **file);
esp_err_t sd_card_deinit(void);

#endif 
