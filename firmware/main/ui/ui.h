// Page switching, status bar and shared widgets. All calls need the LVGL lock.
#pragma once

#include <stdbool.h>
#include <time.h>

#include "board.h"
#include "lvgl.h"

#define UI_BAR_HEIGHT 24
#define UI_WIDTH BOARD_LCD_WIDTH
#define UI_CONTENT_HEIGHT (BOARD_LCD_HEIGHT - UI_BAR_HEIGHT)

#define UI_WIDE (BOARD_LCD_WIDTH >= 480)  // 3.5 inch, 480x320
// The plain ESP32 has no PSRAM: only the visible page and tab exist, and they share one
// data buffer.
#ifdef CONFIG_IDF_TARGET_ESP32
#define UI_LOW_MEMORY 1
#else
#define UI_LOW_MEMORY 0
#endif

typedef enum {
    PAGE_MAIN,  // the swipeable tabs
    PAGE_DETAIL,
    PAGE_STATION,
    PAGE_WIZARD_CALLSIGN,
    PAGE_WIZARD_LOCATOR,
    PAGE_WIFI,
    PAGE_WIFI_ENTRY,
    PAGE_WIFI_SCAN,
    PAGE_WIFI_PASSWORD,
    PAGE_FILTER,
    PAGE_DISPLAY,
    PAGE_ADVANCED,
    PAGE_HWTEST,
    PAGE_UPDATE,
    PAGE_COUNT,
} page_t;

typedef enum {
    TAB_CLOCK,
    TAB_BAND,
    TAB_POTA,
    TAB_DX,
    TAB_MESH,
    TAB_NEWS,
    TAB_SETTINGS,
    TAB_COUNT,
} tab_id_t;

// Shows the boot splash and then "first".
void ui_start(const board_t *board, page_t first);
const board_t *ui_board(void);

// Switches the page after the current event has been handled.
void ui_show(page_t page);
page_t ui_page(void);
// The tab that PAGE_MAIN shows, also while another page is open.
tab_id_t ui_tab(void);
void ui_set_tab(tab_id_t tab);
void ui_set_title(const char *title);

// True while the first run wizard is active.
bool ui_wizard(void);
void ui_wizard_set(bool active);

// A timer that is removed when the page changes. One per page.
void ui_page_timer(lv_timer_cb_t callback, uint32_t period_ms);

// Text for the detail page. An empty "url" shows no QR code.
void ui_show_detail(const char *title, const char *body, const char *url);

// Widgets are added to the focus group in creation order.
lv_group_t *ui_group(void);
lv_obj_t *ui_label(lv_obj_t *parent, const char *text);
lv_obj_t *ui_button(lv_obj_t *parent, const char *text, lv_event_cb_t clicked, void *user_data);
// Labelled one line input. "ready" runs when Enter is pressed.
lv_obj_t *ui_input(lv_obj_t *parent, const char *caption, const char *value, uint32_t max_length,
                   lv_event_cb_t ready);
lv_obj_t *ui_checkbox(lv_obj_t *parent, const char *text, bool checked);
lv_obj_t *ui_row(lv_obj_t *parent);  // wrapping horizontal container
// Plain container without styles, in column layout.
lv_obj_t *ui_column(lv_obj_t *parent);
// Empty line for validation errors.
lv_obj_t *ui_error_label(lv_obj_t *parent);
