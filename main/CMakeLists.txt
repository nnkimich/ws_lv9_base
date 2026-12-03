#cmake_minimum_required(VERSION 3.5)
#include($ENV{IDF_PATH}/tools/cmake/project.cmake)
#project(zircon7)

idf_component_register(
    SRCS "main.c" 
    INCLUDE_DIRS        "."
    REQUIRES esp_lvgl_port esp_lcd driver ws_lcd_component)

idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_compile_options(${lvgl_lib} PRIVATE -Wno-format)
