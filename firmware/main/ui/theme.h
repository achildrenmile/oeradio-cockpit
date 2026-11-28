// Colours and fonts in one place. Placeholder look until the assets of phase 08.
#pragma once

#include "lvgl.h"

#define UI_COLOR_BG lv_color_hex(0x10151c)
#define UI_COLOR_SURFACE lv_color_hex(0x1c2530)
#define UI_COLOR_TEXT lv_color_hex(0xe8edf2)
#define UI_COLOR_MUTED lv_color_hex(0x8b99a8)
#define UI_COLOR_ACCENT lv_color_hex(0x4cc2ff)
#define UI_COLOR_GOOD lv_color_hex(0x3fbf6f)
#define UI_COLOR_FAIR lv_color_hex(0xf2b134)
#define UI_COLOR_POOR lv_color_hex(0xe5534b)
#define UI_COLOR_SEA lv_color_hex(0x16456b)
#define UI_COLOR_LAND lv_color_hex(0x5d9c59)

#define UI_FONT_SMALL (&lv_font_montserrat_12)
#define UI_FONT_NORMAL (&lv_font_montserrat_14)
#define UI_FONT_LARGE (&lv_font_montserrat_28)
#define UI_FONT_HUGE (&lv_font_montserrat_48)

void ui_theme_init(lv_display_t *display);
