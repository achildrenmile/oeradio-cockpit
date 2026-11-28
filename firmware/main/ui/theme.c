#include "theme.h"

void ui_theme_init(lv_display_t *display)
{
    lv_display_set_theme(display, lv_theme_default_init(display, UI_COLOR_ACCENT, UI_COLOR_MUTED,
                                                        true, UI_FONT_NORMAL));
}
