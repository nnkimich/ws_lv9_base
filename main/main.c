

#include "esp_check.h"
#include "esp_lvgl_port.h"
#include "ws_lcd_dev.h"

#define TAG "MAIN"


void create_black_screen(void)
{
  lvgl_port_lock(-1);
  lv_obj_t * scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr, lv_color_make(255, 0, 0), 0);
  lv_obj_clean(scr);
  lv_obj_t * label = lv_label_create(scr);
  lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(label, lv_color_make(255, 255, 255), 0);
  lv_label_set_text(label, "Hello, World!");
    lv_obj_center(label);

    lv_obj_t * btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);
    lv_obj_t * btn_label = lv_label_create(btn);
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_20, 0);
    lv_label_set_text(btn_label, "Click Me");
    lv_obj_align(btn_label, LV_ALIGN_CENTER, 0, 0);

  lv_screen_load(scr);
  lvgl_port_unlock();
}

void app_main()
{
    ESP_ERROR_CHECK(ws_device_initialize());
    create_black_screen();
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
