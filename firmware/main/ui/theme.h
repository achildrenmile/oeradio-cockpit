// Fonts, shared styles and widgets of the look. Colours come from the generated palette.h.
#pragma once

#include "lvgl.h"
#include "palette.h"
#include "ui.h"

LV_FONT_DECLARE(ui_font_12)
LV_FONT_DECLARE(ui_font_16)
LV_FONT_DECLARE(ui_font_24)
LV_FONT_DECLARE(ui_font_48)

#define UI_FONT_SMALL (&ui_font_12)
#define UI_FONT_NORMAL (&ui_font_16)
#define UI_FONT_LARGE (&ui_font_24)
#define UI_FONT_HUGE (&ui_font_48)
// Lists and table-like pages: 12 px would be tiny on the 3.5 inch display.
#define UI_FONT_ROW (UI_WIDE ? UI_FONT_NORMAL : UI_FONT_SMALL)

void ui_theme_init(lv_display_t *display);

// An A8 icon in the given colour.
lv_obj_t *ui_icon(lv_obj_t *parent, const lv_image_dsc_t *icon, lv_color_t color);
void ui_icon_set(lv_obj_t *obj, const lv_image_dsc_t *icon, lv_color_t color);
// Rounded panel without padding, for values that belong together.
lv_obj_t *ui_card(lv_obj_t *parent, int x, int y, int width, int height);
