idf_component_register(SRCS "board.c" "prism_tap.c" "../../imu.c" INCLUDE_DIRS "." "../.."
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_spi esp_lcd log)
