idf_component_register(SRCS "../../amoled_board.c" "../../amoled_qspi_display.c" "../../auto_rotation.c" "../../orientation.c" "../../imu.c"
    INCLUDE_DIRS "../.." PRIV_REQUIRES esp_driver_i2c log)
target_compile_definitions(${COMPONENT_LIB} PRIVATE ZENGADGET_AMOLED_1_8_V2=1)
if(ZENGADGET_ROTATION_DIAGNOSTICS)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE ZENGADGET_ROTATION_DIAGNOSTICS=1)
endif()
