// Logo and splash, chosen at build time (Kconfig "Branding").
#pragma once

#include "lvgl.h"

// The web address of the brand, "" for a generic build.
const char *branding_name(void);
// The small mark of the status bar, in its own colours.
lv_obj_t *branding_mark(lv_obj_t *parent);
// Logo of the boot splash, in the upper half of "screen".
void branding_splash(lv_obj_t *screen);
