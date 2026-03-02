idf_component_register(
    SRCS "sensor_logger.c"
    INCLUDE_DIRS "."
    REQUIRES driver fatfs esp_timer
)
