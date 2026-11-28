#include "theme.h"

#include "lvgl_private.h"  // lv_theme_t, to derive from the default theme

static lv_style_t s_button, s_button_pressed, s_input, s_focus, s_box, s_box_checked;
static lv_theme_t s_theme;

// Runs after the default theme and overrides its look for the widgets of the forms.
static void apply(lv_theme_t *theme, lv_obj_t *obj)
{
    const bool button = lv_obj_check_type(obj, &lv_button_class);
    const bool input = lv_obj_check_type(obj, &lv_textarea_class);
    if (button) {
        lv_obj_add_style(obj, &s_button, LV_PART_MAIN);
        lv_obj_add_style(obj, &s_button_pressed, LV_STATE_PRESSED);
    } else if (input) {
        lv_obj_add_style(obj, &s_input, LV_PART_MAIN);
    } else if (lv_obj_check_type(obj, &lv_checkbox_class)) {
        lv_obj_add_style(obj, &s_box, LV_PART_INDICATOR);
        lv_obj_add_style(obj, &s_box_checked, LV_PART_INDICATOR | LV_STATE_CHECKED);
    }
    if (button || input) {
        lv_obj_add_style(obj, &s_focus, LV_STATE_FOCUS_KEY);
    }
}

static void init_styles(void)
{
    lv_style_init(&s_button);
    lv_style_set_bg_color(&s_button, UI_COLOR_SURFACE_HI);
    lv_style_set_bg_opa(&s_button, LV_OPA_COVER);
    lv_style_set_text_color(&s_button, UI_COLOR_TEXT);
    lv_style_set_radius(&s_button, 6);
    lv_style_set_shadow_width(&s_button, 0);

    lv_style_init(&s_button_pressed);
    lv_style_set_bg_color(&s_button_pressed, UI_COLOR_ACCENT);
    lv_style_set_text_color(&s_button_pressed, UI_COLOR_ACCENT_CONTRAST);

    lv_style_init(&s_input);
    lv_style_set_bg_color(&s_input, UI_COLOR_SURFACE);
    lv_style_set_text_color(&s_input, UI_COLOR_TEXT);
    lv_style_set_border_color(&s_input, UI_COLOR_SURFACE_HI);
    lv_style_set_radius(&s_input, 6);

    lv_style_init(&s_focus);
    lv_style_set_outline_color(&s_focus, UI_COLOR_ACCENT);
    lv_style_set_outline_width(&s_focus, 2);
    lv_style_set_outline_pad(&s_focus, 1);
    lv_style_set_outline_opa(&s_focus, LV_OPA_COVER);

    lv_style_init(&s_box);
    lv_style_set_bg_color(&s_box, UI_COLOR_SURFACE);
    lv_style_set_border_color(&s_box, UI_COLOR_MUTED);

    lv_style_init(&s_box_checked);
    lv_style_set_bg_color(&s_box_checked, UI_COLOR_ACCENT);
    lv_style_set_border_color(&s_box_checked, UI_COLOR_ACCENT);
    lv_style_set_text_color(&s_box_checked, UI_COLOR_ACCENT_CONTRAST);
}

void ui_theme_init(lv_display_t *display)
{
    lv_theme_t *base =
        lv_theme_default_init(display, UI_COLOR_ACCENT, UI_COLOR_MUTED, true, UI_FONT_NORMAL);
    init_styles();
    s_theme = *base;
    lv_theme_set_parent(&s_theme, base);
    lv_theme_set_apply_cb(&s_theme, apply);
    lv_display_set_theme(display, &s_theme);
}

void ui_icon_set(lv_obj_t *obj, const lv_image_dsc_t *icon, lv_color_t color)
{
    if (lv_image_get_src(obj) != icon) {
        lv_image_set_src(obj, icon);
    }
    lv_obj_set_style_image_recolor(obj, color, 0);
    lv_obj_set_style_image_recolor_opa(obj, LV_OPA_COVER, 0);
}

lv_obj_t *ui_icon(lv_obj_t *parent, const lv_image_dsc_t *icon, lv_color_t color)
{
    lv_obj_t *obj = lv_image_create(parent);
    ui_icon_set(obj, icon, color);
    return obj;
}

lv_obj_t *ui_card(lv_obj_t *parent, int x, int y, int width, int height)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, width, height);
    lv_obj_set_style_bg_color(card, UI_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, 6, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE);  // swipes go to the page
    return card;
}
