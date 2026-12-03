#ifndef WS_LCD_DEV_H
#define WS_LCD_DEV_H

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the WS LCD device including LCD panel, touch, and LVGL
 *
 * This function initializes the I2C bus, LCD panel, touch panel, backlight,
 * and LVGL display and input devices.
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_device_initialize(void);

/**
 * @brief Turn on the LCD backlight
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_bl_on(void);

/**
 * @brief Turn off the LCD backlight
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_bl_off(void);

/**
 * @brief Turn on OD0 pin on CH422G expander
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_od0_on(void);

/**
 * @brief Turn off OD0 pin on CH422G expander
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_od0_off(void);

/**
 * @brief Turn on OD1 pin on CH422G expander
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_od1_on(void);

/**
 * @brief Turn off OD1 pin on CH422G expander
 *
 * @return ESP_OK on success, or an error code on failure
 */
esp_err_t ws_lcd_od1_off(void);

/**
 * @brief Read EXI0 pins from CH422G expander
 *
 * @return The value read from the expander pins
 */
uint8_t ws_lcd_exio_read(void);

/**
 * @brief Get the LVGL display handle
 *
 * @return Pointer to the LVGL display
 */
lv_display_t *ws_lcd_get_display(void);

/**
 * @brief Get the LVGL touch input device handle
 *
 * @return Pointer to the LVGL touch input device
 */
lv_indev_t *ws_lcd_get_touch_indev(void);

#ifdef __cplusplus
}
#endif

#endif // WS_LCD_DEV_H