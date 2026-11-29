// Each function fills the given content area.
#pragma once

#include <stdbool.h>

#include "lvgl.h"

void page_main_create(lv_obj_t *content);
// Trackball movement, true if consumed. See board_set_nav_handler().
bool page_main_navigate(int dx, int dy);
void page_detail_create(lv_obj_t *content);
void page_station_create(lv_obj_t *content);
void page_wizard_callsign_create(lv_obj_t *content);
void page_wizard_locator_create(lv_obj_t *content);
void page_filter_create(lv_obj_t *content);
void page_display_create(lv_obj_t *content);
void page_advanced_create(lv_obj_t *content);
void page_wifi_create(lv_obj_t *content);
void page_wifi_entry_create(lv_obj_t *content);
void page_wifi_scan_create(lv_obj_t *content);
void page_wifi_password_create(lv_obj_t *content);
void page_hwtest_create(lv_obj_t *content);
void page_update_create(lv_obj_t *content);
// Scrolls the detail text.
void page_detail_scroll(int delta);
