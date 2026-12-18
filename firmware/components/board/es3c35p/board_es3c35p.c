// LCDwiki / Hosyond ES3C35P: ST77922 480x320 on QSPI, Sitronix touch, PWM backlight, battery.
// There is no keyboard and no trackball. Panel setup follows the ESP-IDF example
// github.com/andrewscherpbier/esp32-s3-display, which runs on this board.
#include "board.h"
#include "board_math.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "es3c35p/pins.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77922.h"
#include "esp_lcd_touch_st7123.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "lcd_init.inc"

#define LCD_HOST SPI2_HOST
#define PANEL_WIDTH 320  // the panel is portrait, LVGL rotates to landscape
#define PANEL_HEIGHT 480
#define DRAW_BUFFER_LINES 32  // two draw buffers and one for rotation, all in internal DMA RAM
#define BACKLIGHT_DUTY_MAX 1023
#define ADC_SAMPLES 8

#ifdef CONFIG_COCKPIT_ES3C35P_FLIP
#define ROTATION LV_DISPLAY_ROTATION_270
#else
#define ROTATION LV_DISPLAY_ROTATION_90
#endif

static const char *TAG = "es3c35p";

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_calibration;
static adc_channel_t s_channel;

static void output(int pin, int level)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, level);
}

static void backlight_init(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = 25000,  // above hearing: the backlight inductor would whine
        .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel = {
        .gpio_num = PIN_TFT_BACKLIGHT,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
    };
    if (ledc_timer_config(&timer) != ESP_OK || ledc_channel_config(&channel) != ESP_OK) {
        ESP_LOGW(TAG, "backlight PWM unavailable");
    }
}

void board_backlight_set(uint8_t percent)
{
    const uint32_t duty = (percent > 100 ? 100 : percent) * BACKLIGHT_DUTY_MAX / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

// The dual gate panel only takes windows that start and end on 4 pixel boundaries.
static void round_area(lv_event_t *event)
{
    lv_area_t *area = lv_event_get_param(event);
    area->x1 &= ~3;
    area->y1 &= ~3;
    area->x2 |= 3;
    area->y2 |= 3;
}

static esp_err_t display_init(lv_display_t **display)
{
    const spi_bus_config_t bus = ST77922_PANEL_BUS_QSPI_CONFIG(
        PIN_TFT_CLK, PIN_TFT_D0, PIN_TFT_D1, PIN_TFT_D2, PIN_TFT_D3,
        PANEL_WIDTH * DRAW_BUFFER_LINES * sizeof(uint16_t));
    ESP_RETURN_ON_ERROR(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "spi bus");

    esp_lcd_panel_io_handle_t io = NULL;
    const esp_lcd_panel_io_spi_config_t io_config =
        ST77922_PANEL_IO_QSPI_CONFIG(PIN_TFT_CS, NULL, NULL);
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(LCD_HOST, &io_config, &io), TAG, "panel io");

    const st77922_vendor_config_t vendor_config = {
        .init_cmds = lcd_init_cmds,
        .init_cmds_size = sizeof(lcd_init_cmds) / sizeof(lcd_init_cmds[0]),
        .flags = {.use_qspi_interface = 1},
    };
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = GPIO_NUM_NC,  // software reset
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = (void *)&vendor_config,
    };
    esp_lcd_panel_handle_t panel = NULL;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st77922(io, &panel_config, &panel), TAG, "panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), TAG, "invert");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), TAG, "on");

    lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    port_config.task_stack = 10240;  // the pages format their texts on this task
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port_config), TAG, "lvgl port");

    const lvgl_port_display_cfg_t display_config = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = PANEL_WIDTH * DRAW_BUFFER_LINES,
        .double_buffer = true,
        .hres = PANEL_WIDTH,
        .vres = PANEL_HEIGHT,
        .color_format = LV_COLOR_FORMAT_RGB565,
        // The controller cannot swap rows and columns, so LVGL rotates in software.
        .flags = {.buff_dma = true, .swap_bytes = true, .sw_rotate = true},
    };
    *display = lvgl_port_add_disp(&display_config);
    if (!*display || !lvgl_port_lock(0)) {
        return ESP_FAIL;
    }
    lv_display_add_event_cb(*display, round_area, LV_EVENT_INVALIDATE_AREA, NULL);
    lv_display_set_rotation(*display, ROTATION);  // LVGL rotates the touch points as well
    lvgl_port_unlock();
    return ESP_OK;
}

// The controller holds SDA low while in reset, so release it before the bus comes up.
// It needs far longer to start than the touch component waits.
static void touch_reset(void)
{
    output(PIN_TOUCH_RESET, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_TOUCH_RESET, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
}

static void touch_init(board_t *board)
{
    touch_reset();
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bus_config, &bus) != ESP_OK) {
        ESP_LOGW(TAG, "I2C bus init failed");
        return;
    }
    esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_ST7123_CONFIG();
    io_config.scl_speed_hz = 400000;
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_touch_handle_t touch = NULL;
    const esp_lcd_touch_config_t config = {
        .x_max = PANEL_WIDTH,
        .y_max = PANEL_HEIGHT,
        .rst_gpio_num = GPIO_NUM_NC,  // reset above
        .int_gpio_num = GPIO_NUM_NC,  // polled
    };
    if (esp_lcd_new_panel_io_i2c(bus, &io_config, &io) != ESP_OK ||
        esp_lcd_touch_new_i2c_st7123(io, &config, &touch) != ESP_OK) {
        ESP_LOGW(TAG, "no touch controller at 0x%02X", TOUCH_I2C_ADDR);
        return;
    }
    const lvgl_port_touch_cfg_t touch_config = {.disp = board->display, .handle = touch};
    board->touch = lvgl_port_add_touch(&touch_config);
}

static void battery_init(void)
{
    adc_unit_t unit;
    if (adc_oneshot_io_to_channel(PIN_BATTERY_ADC, &unit, &s_channel) != ESP_OK) {
        return;
    }
    const adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = unit};
    const adc_oneshot_chan_cfg_t channel_config = {.atten = ADC_ATTEN_DB_12,
                                                   .bitwidth = ADC_BITWIDTH_DEFAULT};
    const adc_cali_curve_fitting_config_t calibration_config = {
        .unit_id = unit,
        .chan = s_channel,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_oneshot_new_unit(&unit_config, &s_adc) != ESP_OK ||
        adc_oneshot_config_channel(s_adc, s_channel, &channel_config) != ESP_OK ||
        adc_cali_create_scheme_curve_fitting(&calibration_config, &s_calibration) != ESP_OK) {
        ESP_LOGW(TAG, "battery ADC unavailable");
        s_calibration = NULL;
    }
}

int board_battery_mv(void)
{
    if (!s_calibration) {
        return 0;
    }
    int sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) {
        int raw = 0, millivolts = 0;
        if (adc_oneshot_read(s_adc, s_channel, &raw) != ESP_OK ||
            adc_cali_raw_to_voltage(s_calibration, raw, &millivolts) != ESP_OK) {
            return 0;
        }
        sum += millivolts;
    }
    return sum / ADC_SAMPLES * BATTERY_DIVIDER;
}

int board_battery_percent(int millivolts)
{
    return board_math_battery_percent(millivolts);
}

esp_err_t board_init(board_t *board)
{
    *board = (board_t){0};

    output(PIN_AMP_SHUTDOWN, 1);  // keep the unused speaker amplifier off
    backlight_init();
    ESP_RETURN_ON_ERROR(display_init(&board->display), TAG, "display");
    touch_init(board);
    battery_init();
    board_backlight_set(100);
    return ESP_OK;
}

bool board_lvgl_lock(uint32_t timeout_ms)
{
    return lvgl_port_lock(timeout_ms);
}

void board_lvgl_unlock(void)
{
    lvgl_port_unlock();
}

// ---- inputs this board does not have

void board_set_nav_handler(board_nav_handler_t handler)
{
}

esp_err_t board_keyboard_backlight_set(uint8_t duty)
{
    return ESP_ERR_NOT_SUPPORTED;
}

uint32_t board_last_key(void)
{
    return 0;
}

void board_trackball_counts(board_trackball_counts_t *counts)
{
    *counts = (board_trackball_counts_t){0};
}
