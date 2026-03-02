#include "sd_card.h"
#include "config.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "SD_CARD";
static sdmmc_card_t *sd_card = NULL;

esp_err_t sd_card_init(void)
{
    esp_err_t ret;
    
    // Configure SPI bus
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SD_MOSI_PIN,
        .miso_io_num = SD_MISO_PIN,
        .sclk_io_num = SD_CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };
    
    ret = spi_bus_initialize(host.slot, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Mount FAT filesystem
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };
    
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SD_CS_PIN;
    slot_config.host_id = host.slot;
    
    ret = esp_vfs_fat_sdspi_mount("/sdcard", &host, &slot_config, &mount_config, &sd_card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount SD card: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "SD card mounted successfully");
    return ESP_OK;
}

esp_err_t sd_card_open_log_file(FILE **file)
{
    // Create filename with timestamp
    char filename[64];
    snprintf(filename, sizeof(filename), "/sdcard/sensor_log_%lld.csv", esp_timer_get_time());
    
    *file = fopen(filename, "w");
    if (*file == NULL) {
        ESP_LOGE(TAG, "Failed to open log file");
        return ESP_FAIL;
    }
    
    // Write CSV header
    fprintf(*file, "Timestamp_us,Sequence,Data0,Data1,Data2,Processed\n");
    fflush(*file);
    
    ESP_LOGI(TAG, "Log file opened: %s", filename);
    return ESP_OK;
}

esp_err_t sd_card_deinit(void)
{
    if (sd_card != NULL) {
        esp_vfs_fat_sdcard_unmount("/sdcard", sd_card);
        sd_card = NULL;
    }
    return ESP_OK;
}
