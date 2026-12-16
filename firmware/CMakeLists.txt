cmake_minimum_required(VERSION 3.16)

set(ZENGADGET_BOARD "" CACHE STRING "ZenGadget board profile")
set_property(CACHE ZENGADGET_BOARD PROPERTY STRINGS lcd-2.8c amoled-1.75c)

if(NOT ZENGADGET_BOARD STREQUAL "lcd-2.8c" AND NOT ZENGADGET_BOARD STREQUAL "amoled-1.75c")
    message(FATAL_ERROR "Set ZENGADGET_BOARD to lcd-2.8c or amoled-1.75c")
endif()

set(IDF_TARGET esp32s3)
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/boards/common.defaults;${CMAKE_CURRENT_LIST_DIR}/boards/${ZENGADGET_BOARD}.defaults")
option(ZENGADGET_USB_LIVE "Enable temporary USB provisioning for the live dashboard" OFF)
if(ZENGADGET_USB_LIVE)
    list(APPEND SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/boards/usb-live.defaults")
endif()
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/boards/${ZENGADGET_BOARD}/zengadget_board")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_CURRENT_LIST_DIR}/boards/${ZENGADGET_BOARD}.lock")
project(zengadget)
