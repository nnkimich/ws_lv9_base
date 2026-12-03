idf_component_register(
    SRCS "src/ws_lcd_dev.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_lcd_touch_gt911 esp_lvgl_port lvgl
)