cmake_minimum_required(VERSION 3.16)
project(zengadget_simulator LANGUAGES C)

set(LVGL_DIR "${CMAKE_CURRENT_LIST_DIR}/../managed_components/lvgl__lvgl" CACHE PATH "LVGL 9.5.0 source directory")
if(NOT EXISTS "${LVGL_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Build either firmware profile first to download LVGL, or set LVGL_DIR to LVGL 9.5.0 sources.")
endif()

find_package(SDL2 CONFIG REQUIRED)
find_package(CURL REQUIRED)
find_package(json-c CONFIG REQUIRED)
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/lv_conf.h")
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "Build LVGL demos")
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "Build LVGL examples")
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "Build ThorVG")
add_subdirectory("${LVGL_DIR}" lvgl)
target_link_libraries(lvgl PUBLIC SDL2::SDL2)

add_executable(zengadget_simulator MACOSX_BUNDLE main.c zenmux_live.c ../main/dashboard.c ../main/mock_data.c
    ../main/quota_aquarium.c ../main/zenmux_logo.c)
set_target_properties(zengadget_simulator PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "ZenGadget Simulator"
    MACOSX_BUNDLE_GUI_IDENTIFIER "dev.zengadget.simulator")
target_include_directories(zengadget_simulator PRIVATE ../main)
target_link_libraries(zengadget_simulator PRIVATE lvgl::lvgl CURL::libcurl json-c::json-c)
