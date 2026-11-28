// LVGL settings of the simulator. Keep the widgets and fonts in line with sdkconfig.defaults.
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
// Default font of LVGL and fallback of the project fonts for LV_SYMBOL_*.
#define LV_FONT_MONTSERRAT_14 1
#define LV_USE_QRCODE 1
#define LV_BUILD_EXAMPLES 0

#endif
