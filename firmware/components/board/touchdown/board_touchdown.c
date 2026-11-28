// ESP32 TouchDown: ILI9488 480x320 on SPI, FT62x6 capacitive touch, PWM backlight, battery.
// There is no keyboard and no trackball.
#include "board.h"
#include "board_math.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_lcd_ili9488.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "touchdown/pins.h"

#define LCD_HOST SPI2_HOST
// The vendor example uses 27 MHz; 40 MHz is common for this panel and a third faster.
#define LCD_CLOCK_HZ (40 * 1000 * 1000)
#define DRAW_BUFFER_LINES 10             // internal RAM is scarce without PSRAM
#define I2C_TIMEOUT_MS 20
#define BACKLIGHT_DUTY_MAX 255
#define ADC_SAMPLES 8

static const char *TAG = "touchdown";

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
        .duty_resolution = LEDC_TIMER_8_BIT,
        .freq_hz = 5000,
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

static esp_err_t display_init(lv_display_t **display)
{
    const size_t pixels = BOARD_LCD_WIDTH * DRAW_BUFFER_LINES;
    const spi_bus_config_t bus = {
        .mosi_io_num = PIN_SPI_MOSI,
        .miso_io_num = PIN_SPI_MISO,
        .sclk_io_num = PIN_SPI_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = pixels * 3,  // the panel takes 18 bit colour over SPI
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "spi bus");

    esp_lcd_panel_io_handle_t io = NULL;
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = PIN_TFT_CS,
        .dc_gpio_num = PIN_TFT_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_CLOCK_HZ,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(LCD_HOST, &io_config, &io), TAG, "panel io");

    esp_lcd_panel_handle_t panel = NULL;
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_TFT_RESET,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 18,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ili9488(io, &panel_config, pixels, &panel), TAG,
                        "panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), TAG, "on");

    lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    port_config.task_stack = 10240;  // the pages format their texts on this task
    ESP_RETURN_ON_ERROR(lvgl_port_init(&port_config), TAG, "lvgl port");

    const lvgl_port_display_cfg_t display_config = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = pixels,
        .double_buffer = false,
        .hres = BOARD_LCD_WIDTH,
        .vres = BOARD_LCD_HEIGHT,
        // Landscape, TFT_eSPI rotation 1 (MADCTL MV). This panel driver sets the MX bit when
        // mirror_x is false, so "true" means not mirrored.
        .rotation = {.swap_xy = true, .mirror_x = true, .mirror_y = false},
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {.buff_dma = true},
    };
    *display = lvgl_port_add_disp(&display_config);
    return *display ? ESP_OK : ESP_FAIL;
}

static void touch_init(board_t *board)
{
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bus_config, &bus) != ESP_OK ||
        i2c_master_probe(bus, TOUCH_I2C_ADDR, I2C_TIMEOUT_MS) != ESP_OK) {
        ESP_LOGW(TAG, "no FT62x6 touch controller");
        return;
    }
    esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
    io_config.scl_speed_hz = 400000;
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_touch_handle_t touch = NULL;
    // Panel coordinates are portrait. The driver mirrors first and swaps afterwards:
    // screen x = panel y, screen y = 320 - panel x, as in the vendor's drawing example.
    const esp_lcd_touch_config_t config = {
        .x_max = BOARD_LCD_HEIGHT,
        .y_max = BOARD_LCD_WIDTH,
        .rst_gpio_num = GPIO_NUM_NC,
        .int_gpio_num = PIN_TOUCH_INT,
        .flags = {.swap_xy = 1, .mirror_x = 1, .mirror_y = 0},
    };
    if (esp_lcd_new_panel_io_i2c(bus, &io_config, &io) != ESP_OK ||
        esp_lcd_touch_new_i2c_ft5x06(io, &config, &touch) != ESP_OK) {
        ESP_LOGW(TAG, "touch init failed");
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
    const adc_cali_line_fitting_config_t calibration_config = {
        .unit_id = unit,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_oneshot_new_unit(&unit_config, &s_adc) != ESP_OK ||
        adc_oneshot_config_channel(s_adc, s_channel, &channel_config) != ESP_OK ||
        adc_cali_create_scheme_line_fitting(&calibration_config, &s_calibration) != ESP_OK) {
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

    output(PIN_BUZZER, 0);
    output(PIN_SDCARD_CS, 1);  // deselect the card on the shared SPI bus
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
