#ifndef BSP_H
#define BSP_H

#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"

#define BSP_LCD_BK_LIGHT_ON_LEVEL 1
#define BSP_LCD_BK_LIGHT_OFF_LEVEL (!BSP_LCD_BK_LIGHT_ON_LEVEL)
#define BSP_LCD_GPIO_BK_LIGHT GPIO_NUM_NC
#define BSP_LCD_GPIO_HSYNC GPIO_NUM_46
#define BSP_LCD_GPIO_VSYNC GPIO_NUM_3
#define BSP_LCD_GPIO_DE GPIO_NUM_5
#define BSP_LCD_GPIO_PCLK GPIO_NUM_7
#define BSP_LCD_GPIO_DATA() { \
    GPIO_NUM_14,                 \
    GPIO_NUM_38,                  \
    GPIO_NUM_18,                  \
    GPIO_NUM_17,                  \
    GPIO_NUM_10,                  \
    GPIO_NUM_39,                  \
    GPIO_NUM_0,                 \
    GPIO_NUM_45,                  \
    GPIO_NUM_48,                  \
    GPIO_NUM_47,                 \
    GPIO_NUM_21,                  \
    GPIO_NUM_1,                 \
    GPIO_NUM_2,                 \
    GPIO_NUM_42,                 \
    GPIO_NUM_41,                 \
    GPIO_NUM_40,                 \
}
#define BSP_LCD_GPIO_DISP GPIO_NUM_NC

// The pixel number in horizontal and vertical
#define BSP_LCD_H_RES 800
#define BSP_LCD_V_RES 480
/*
#define BSP_LCD_PANEL_TIMING()         \
    (esp_lcd_rgb_timing_t)             \
    {                                  \
        .pclk_hz = 16000000,           \
        .h_res = BSP_LCD_H_RES,        \
        .v_res = BSP_LCD_V_RES,        \
        .hsync_pulse_width = 4,       \
        .hsync_back_porch = 8,        \
        .hsync_front_porch = 8,       \
        .vsync_pulse_width = 4,       \
        .vsync_back_porch = 8,         \
        .vsync_front_porch = 8,       \
        .flags.pclk_active_neg = true, \
    }
*/

#define BSP_LCD_PANEL_TIMING()         \
    (esp_lcd_rgb_timing_t)             \
    {                                  \
        .pclk_hz = 16000000,           \
        .h_res = BSP_LCD_H_RES,        \
        .v_res = BSP_LCD_V_RES,        \
        .hsync_pulse_width = 30,       \
        .hsync_back_porch = 16,        \
        .hsync_front_porch = 20,       \
        .vsync_pulse_width = 13,       \
        .vsync_back_porch = 10,        \
        .vsync_front_porch = 22,       \
        .flags.pclk_active_neg = true, \
    }


// #define BSP_TOUCH_GPIO_SCL GPIO_NUM_9
// #define BSP_TOUCH_GPIO_SDA GPIO_NUM_8
#define BSP_TOUCH_GPIO_INT GPIO_NUM_NC
#define BSP_TOUCH_GPIO_RST GPIO_NUM_NC

// #define I2C_MASTER_NUM              0       /*!< I2C master i2c port number, the number of i2c peripheral interfaces available will depend on the chip */
#define BSP_I2C_MASTER_TIMEOUT_MS       1000

// Definitions for I2C pins (unchanged)
#define BSP_I2C_MASTER_SCL_IO         9
#define BSP_I2C_MASTER_SDA_IO         8
#define BSP_I2C_MASTER_FREQ_HZ        400000
#define BSP_I2C_MASTER_PORT_NUM       0   // Number of I2C master port (0 or 1, depending on the ESP32 variant)

#define BSP_CH422G_I2C_ADDR           0x24

// GT911 (unchanged)
// #define GT911_I2C_ADDR             0x5D

// Definitions for CH422G pins (connected to the expander)
#define BSP_EXIO1_TOUCH_RST            (1 << 0)  // EXIO1 - Touch Reset
#define BSP_EXIO2_LCD_EN                (1 << 1)  // EXIO2 - LCD Enable/Backlight
#define BSP_EXIO3_LCD_RST               (1 << 2)  // EXIO3 - LCD Reset




#endif