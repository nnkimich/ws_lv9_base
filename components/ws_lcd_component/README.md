# WS LCD Component

This ESP-IDF component provides initialization and control functions for WS LCD devices - ESP32-S3 7inch Display Development Board 800×480, including RGB LCD panels, touch panels, and LVGL integration.

## Features

- RGB LCD panel initialization
- GT911 touch panel support
- CH422G I2C expander control for backlight and GPIO
- LVGL display and input device setup
- Backlight control functions
- GPIO control via CH422G expander

## Usage

1. Add this component to your ESP-IDF project by placing it in the `components/` directory or using it as a managed component.

2. Include the header in your code:
   ```c
   #include "ws_lcd_dev.h"
   ```

3. Initialize the device:
   ```c
   esp_err_t ret = ws_device_initialize();
   if (ret != ESP_OK) {
       // Handle error
   }
   ```

4. Use the provided functions to control backlight and GPIO:
   ```c
   ws_lcd_bl_on();  // Turn on backlight
   ws_lcd_bl_off(); // Turn off backlight
   ws_lcd_od0_on(); // Control GPIO via CH422G
   ```

## Dependencies

- esp_lcd
- esp_lvgl_port
- lvgl
- driver
- esp_lcd_touch_gt911

## API Reference

- `ws_device_initialize()`: Initialize all LCD components
- `ws_lcd_bl_on()`: Turn on LCD backlight
- `ws_lcd_bl_off()`: Turn off LCD backlight
- `ws_lcd_od0_on/off()`: Control OD0 pin
- `ws_lcd_od1_on/off()`: Control OD1 pin
- `ws_lcd_exio_read()`: Read EXI0 pins
- `ws_lcd_get_display()`: Get LVGL display handle
- `ws_lcd_get_touch_indev()`: Get LVGL touch input device handle