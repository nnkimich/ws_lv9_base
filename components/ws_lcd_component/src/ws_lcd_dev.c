// #include "ws_lcd.h"




#include "esp_check.h"

#include "bsp_ws.h"

#include "esp_lvgl_port.h"

// #include "lv_examples.h"
// #include "lv_demos.h"

#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "wsport";

#define I2C_TIMEOUT (BSP_I2C_MASTER_TIMEOUT_MS/portTICK_PERIOD_MS)

/* LCD settings */
#define APP_LCD_LVGL_FULL_REFRESH           (0)
#define APP_LCD_LVGL_DIRECT_MODE            (1)
#define APP_LCD_LVGL_AVOID_TEAR             (1)
#define APP_LCD_RGB_BOUNCE_BUFFER_MODE      (1)
#define APP_LCD_DRAW_BUFF_DOUBLE            (0)
#define APP_LCD_DRAW_BUFF_HEIGHT            (100)
#define APP_LCD_RGB_BUFFER_NUMS             (2)
#define APP_LCD_RGB_BOUNCE_BUFFER_HEIGHT    (10)


static esp_lcd_panel_handle_t lcd_panel = NULL;

static i2c_master_bus_handle_t my_bus = NULL;
static esp_lcd_panel_io_handle_t touch_io_handle = NULL;
static esp_lcd_touch_handle_t touch_handle = NULL;
static i2c_master_dev_handle_t ch422_handle = NULL;

/* LVGL display and touch */
static lv_display_t *lvgl_disp = NULL;
static lv_indev_t *lvgl_touch_indev = NULL;


static esp_err_t ws_lcd_init(esp_lcd_panel_handle_t *lp)
{
    esp_err_t ret = ESP_OK;

    ESP_LOGI(TAG, "Initialize RGB panel");
    const esp_lcd_rgb_panel_config_t conf = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = BSP_LCD_PANEL_TIMING(),
        .data_width = 16,
        .num_fbs = APP_LCD_RGB_BUFFER_NUMS,
#ifdef APP_LCD_RGB_BOUNCE_BUFFER_MODE
        .bounce_buffer_size_px = BSP_LCD_H_RES * APP_LCD_RGB_BOUNCE_BUFFER_HEIGHT,
#endif
        .hsync_gpio_num = BSP_LCD_GPIO_HSYNC,
        .vsync_gpio_num = BSP_LCD_GPIO_VSYNC,
        .de_gpio_num = BSP_LCD_GPIO_DE,
        .pclk_gpio_num = BSP_LCD_GPIO_PCLK,
        .disp_gpio_num = BSP_LCD_GPIO_DISP,
        .data_gpio_nums = BSP_LCD_GPIO_DATA(),
        .flags.fb_in_psram = 1,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_rgb_panel(&conf, lp), err, TAG, "RGB init failed");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(*lp), err, TAG, "LCD init failed");
    return ret;

err:
    if (*lp) esp_lcd_panel_del(*lp);

    return ret;
}

static esp_err_t ch422g_write_output(uint8_t value) {
    return i2c_master_transmit(ch422_handle, &value, 1, -1);
}

static esp_err_t ch422g_read_output(uint8_t *value) {
    return i2c_master_receive(ch422_handle, value, 1, -1);
}

static void i2c_master_init(void) {

    i2c_master_bus_config_t i2c_bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = BSP_I2C_MASTER_PORT_NUM,      // Port number for I2C master
        .scl_io_num = BSP_I2C_MASTER_SCL_IO,
        .sda_io_num = BSP_I2C_MASTER_SDA_IO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true, // Важно за SDA/SCL
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_config, &my_bus));
    ESP_LOGI(TAG, "I2C Master bus initialized");

    // 2. Добавяне на CH422G като устройство на шината
    i2c_device_config_t ch422g_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BSP_CH422G_I2C_ADDR,
        .scl_speed_hz = BSP_I2C_MASTER_FREQ_HZ,
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(my_bus, &ch422g_cfg, &ch422_handle));
    ESP_LOGI(TAG, "CH422G added to I2C bus");
}

static esp_err_t ws_touch_init(void)
{
    ESP_LOGI(TAG, "Initializing CH422G...");
    
    // Test for communication with CH422G
    uint8_t test_value = 0;
    if (ch422g_read_output(&test_value) == ESP_OK) ESP_LOGI(TAG, "CH422G opened, value: 0x%02X", test_value);
    else {
        ESP_LOGE(TAG, "Error communicating with CH422G");
        return ESP_FAIL;
    }
    
    // Switch EXIO2 and hold RESET active (0)
    ch422g_write_output(BSP_EXIO2_LCD_EN);  // Only EXIO2 = 1, EXIO3 = 0 (LCD in reset)
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Release LCD from reset (EXIO3 = 1)
    ch422g_write_output(BSP_EXIO2_LCD_EN | BSP_EXIO3_LCD_RST);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    ESP_LOGI(TAG, "LCD on and released from reset");

    if (!touch_io_handle)
    {
        ESP_LOGI(TAG, "creating touch panel io");
        esp_lcd_panel_io_i2c_config_t tp_io_cfg =
            ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
        tp_io_cfg.scl_speed_hz = BSP_I2C_MASTER_FREQ_HZ;
        ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(my_bus, &tp_io_cfg, &touch_io_handle),
                            TAG, "Failed to crate touch panel io");
    }

    if (ch422_handle)
    {
        uint8_t buf;
        /* configure CH422G pin as output */
        buf = 0x01;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &buf, 1,
            BSP_I2C_MASTER_TIMEOUT_MS/portTICK_PERIOD_MS), TAG, "CH422G config failed");
        /* drive RST low */
        buf = 0x2C;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &buf, 1,
            BSP_I2C_MASTER_TIMEOUT_MS/portTICK_PERIOD_MS), TAG, "drive rst low failed");
        vTaskDelay(pdMS_TO_TICKS(100));
        /* release RST high */
        buf = 0x2E;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &buf, 1,
            BSP_I2C_MASTER_TIMEOUT_MS/portTICK_PERIOD_MS), TAG, "release rst failed");
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    const esp_lcd_touch_config_t tp_cfg = {
        .x_max = BSP_LCD_H_RES,
        .y_max = BSP_LCD_V_RES,
        .rst_gpio_num = BSP_TOUCH_GPIO_RST,
        .int_gpio_num = BSP_TOUCH_GPIO_INT,
    };

    return esp_lcd_touch_new_i2c_gt911(touch_io_handle, &tp_cfg, &touch_handle);
}

static esp_err_t ws_lvgl_init(esp_lcd_panel_handle_t lp, lv_display_t **lv_disp, lv_indev_t **lv_touch_indev)
{
    /* Initialize LVGL */
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,         /* LVGL task priority */
        .task_stack = 8192,         /* LVGL task stack size */
        .task_affinity = -1,        /* LVGL task pinned to core (-1 is no affinity) */
        .task_max_sleep_ms = 500,   /* Maximum sleep in LVGL task */
        .timer_period_ms = 5        /* LVGL timer tick period in ms */
    };
    ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl_cfg), TAG, "LVGL port initialization failed");

    uint32_t buff_size = BSP_LCD_H_RES * APP_LCD_DRAW_BUFF_HEIGHT;
#if APP_LCD_LVGL_FULL_REFRESH || APP_LCD_LVGL_DIRECT_MODE
    buff_size = BSP_LCD_H_RES * BSP_LCD_V_RES;
#endif

    /* Add LCD screen */
    ESP_LOGD(TAG, "Add LCD screen");
    const lvgl_port_display_cfg_t disp_cfg = {
        .panel_handle = lp,
        .buffer_size = buff_size,
        .double_buffer = APP_LCD_DRAW_BUFF_DOUBLE,
        .hres = BSP_LCD_H_RES,
        .vres = BSP_LCD_V_RES,
        .monochrome = false,
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565,
#endif
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = false,
            .buff_spiram = false,
#if APP_LCD_LVGL_FULL_REFRESH
            .full_refresh = true,
#elif APP_LCD_LVGL_DIRECT_MODE
            .direct_mode = true,
#endif
#if LVGL_VERSION_MAJOR >= 9
            .swap_bytes = false,
#endif
        }
    };
    const lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = {
#if APP_LCD_RGB_BOUNCE_BUFFER_MODE
            .bb_mode = true,
#else
            .bb_mode = false,
#endif
#if APP_LCD_LVGL_AVOID_TEAR
            .avoid_tearing = true,
#else
            .avoid_tearing = false,
#endif
        }
    };
    *lv_disp = lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);

    /* Add touch input (for selected screen) */
    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = *lv_disp,
        .handle = touch_handle,
    };
    *lv_touch_indev = lvgl_port_add_touch(&touch_cfg);
    
    return ESP_OK;
}


/******************************* Turn on the screen backlight **************************************/
esp_err_t ws_lcd_bl_on()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");

    // Pull the backlight pin high to light the screen backlight
    write_buf = 0x1E;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

/******************************* Turn off the screen backlight **************************************/
esp_err_t IRAM_ATTR ws_lcd_bl_off()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");

    // Turn off the screen backlight by pulling the backlight pin low
    write_buf = 0x1A;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

esp_err_t ws_device_initialize(void)
{
    i2c_master_init();
    ESP_ERROR_CHECK(ws_lcd_init(&lcd_panel));
    ESP_ERROR_CHECK(ws_touch_init());
    ESP_ERROR_CHECK(ws_lcd_bl_on());
    ESP_ERROR_CHECK(ws_lvgl_init(lcd_panel, &lvgl_disp, &lvgl_touch_indev));

    return ESP_OK;
}


// /******************************* Turn on OD0 CH422G expander pin **************************************/
esp_err_t IRAM_ATTR ws_lcd_od0_on()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "CH422G config failed");

    // Turn on OD0 by writing 0x1E to the expander
    write_buf = 0x1E;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

// /******************************* Turn off OD0 CH422G expander pin **************************************/
esp_err_t IRAM_ATTR ws_lcd_od0_off()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "CH422G config failed");

    // Turn on OD0 by writing 0x1E to the expander
    write_buf = 0x1A;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

// /******************************* Turn on OD1 CH422G expander pin **************************************/
esp_err_t IRAM_ATTR ws_lcd_od1_on()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "CH422G config failed");

    // Turn on OD1 by writing 0x1E to the expander
    write_buf = 0x02;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

// /******************************* Turn off OD1 CH422G expander pin **************************************/
esp_err_t IRAM_ATTR ws_lcd_od1_off()
{
    // Configure CH422G to output mode
    uint8_t write_buf = 0x01;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "CH422G config failed");

    // Turn off OD1 by writing 0x1A to the expander
    write_buf = 0x1A;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "Failed to write to CH422G");
    return ESP_OK;
}

// /******************************* Read EXI0 CH422G expander pins **************************************/
uint8_t IRAM_ATTR ws_lcd_exio_read()
{
    // Configure CH422G to input mode
    uint8_t write_buf = 0x00;
    ESP_RETURN_ON_ERROR(i2c_master_transmit(ch422_handle, &write_buf, 1, I2C_TIMEOUT), TAG, "CH422G config failed");

    // Read EXI0 from the expander
    uint8_t value = 0;
    ESP_RETURN_ON_ERROR(i2c_master_receive(ch422_handle, &value, 1, I2C_TIMEOUT), TAG, "Failed to read from CH422G");
    return ESP_OK;
}



// uint8_t CH422G_io_input(uint8_t pin) //8-bit data between 00H and 0FFH,0 output low level, for 1 output high level 
// {
//     uint8_t value = 0;
//     write_output_reg(CH422G_Mode, 0); //Set IO to the input mode 
//     read_input_reg(CH422G_IO_IN,&value);
//     return (value & pin);
// }

lv_display_t *ws_lcd_get_display(void)
{
    return lvgl_disp;
}

lv_indev_t *ws_lcd_get_touch_indev(void)
{
    return lvgl_touch_indev;
}