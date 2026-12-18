// Hardware abstraction for the LilyGO T-Deck v1 and the ES3C35P (both esp32s3) and the
// ESP32 TouchDown (esp32).
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "lvgl.h"
#include "sdkconfig.h"

#if defined(CONFIG_IDF_TARGET_ESP32) || defined(CONFIG_COCKPIT_BOARD_ES3C35P)
#define BOARD_LCD_WIDTH 480
#define BOARD_LCD_HEIGHT 320
#else
#define BOARD_LCD_WIDTH 320
#define BOARD_LCD_HEIGHT 240
#endif

typedef struct {
    lv_display_t *display;
    lv_indev_t *touch;     // NULL if the controller did not answer
    lv_indev_t *keypad;    // NULL without a keyboard: the UI shows one on screen
    lv_indev_t *encoder;   // trackball, NULL if there is none
} board_t;

typedef struct {
    uint32_t up, down, left, right, click;
} board_trackball_counts_t;

// Powers the peripherals and starts LVGL. Only a display failure is fatal.
esp_err_t board_init(board_t *board);

// Lock the LVGL mutex before calling lv_* from outside LVGL callbacks.
bool board_lvgl_lock(uint32_t timeout_ms);
void board_lvgl_unlock(void);

// Called from the LVGL task with trackball steps (right and down are positive).
// If it returns false, the steps move the focus as an LVGL encoder.
typedef bool (*board_nav_handler_t)(int dx, int dy);
void board_set_nav_handler(board_nav_handler_t handler);

void board_backlight_set(uint8_t percent);
esp_err_t board_keyboard_backlight_set(uint8_t duty);

// Battery voltage in mV, 0 if it cannot be read. Shows the charge voltage on USB power.
int board_battery_mv(void);
int board_battery_percent(int millivolts);

// Raw values for diagnostics.
uint32_t board_last_key(void);
void board_trackball_counts(board_trackball_counts_t *counts);
