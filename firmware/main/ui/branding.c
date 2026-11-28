// The only place that knows the oeradio.at logo. A generic build contains none of it.
#include "branding.h"

#include "sdkconfig.h"
#include "theme.h"

#ifdef CONFIG_COCKPIT_BRANDING_GENERIC

#include "assets/icons.h"

const char *branding_name(void)
{
    return "";
}

lv_obj_t *branding_mark(lv_obj_t *parent)
{
    return ui_icon(parent, &icon_brand_generic, UI_COLOR_ACCENT);
}

void branding_splash(lv_obj_t *screen)
{
    lv_obj_t *icon = ui_icon(screen, &icon_brand_generic_large, UI_COLOR_ACCENT);
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 50);
}

#else

#include "assets/brand_oeradio.h"

const char *branding_name(void)
{
    return "oeradio.at";
}

lv_obj_t *branding_mark(lv_obj_t *parent)
{
    lv_obj_t *mark = lv_image_create(parent);
    lv_image_set_src(mark, &brand_mark);
    return mark;
}

void branding_splash(lv_obj_t *screen)
{
    lv_obj_t *image = lv_image_create(screen);
    lv_image_set_src(image, &brand_splash);
    lv_obj_align(image, LV_ALIGN_CENTER, 0, 0);  // its background is the screen colour
}

#endif
