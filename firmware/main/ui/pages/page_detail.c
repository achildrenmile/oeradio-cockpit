// One POTA or DX spot, or a news item with its QR code.
#include <string.h>

#include "pages.h"
#include "strings_de.h"
#include "text.h"
#include "theme.h"
#include "ui.h"

static char s_title[400], s_body[1024], s_url[256];
static lv_obj_t *s_content;

void ui_show_detail(const char *title, const char *body, const char *url)
{
    text_copy(s_title, sizeof(s_title), title);
    text_copy(s_body, sizeof(s_body), body);
    text_copy(s_url, sizeof(s_url), url);
    ui_show(PAGE_DETAIL);
}

static void close_detail(lv_event_t *event)
{
    ui_show(PAGE_MAIN);
}

static void key(lv_event_t *event)
{
    const uint32_t code = lv_event_get_key(event);
    if (code == LV_KEY_ESC || code == LV_KEY_BACKSPACE) {
        ui_show(PAGE_MAIN);
    }
}

void page_detail_scroll(int delta)
{
    if (s_content && delta) {
        // Do not scroll past the ends.
        const int32_t room = delta > 0 ? lv_obj_get_scroll_bottom(s_content)
                                       : lv_obj_get_scroll_top(s_content);
        int32_t step = room < 40 ? room : 40;
        if (step > 0) {
            lv_obj_scroll_by(s_content, 0, delta > 0 ? -step : step, LV_ANIM_OFF);
        }
    }
}

void page_detail_create(lv_obj_t *content)
{
    s_content = content;
    lv_obj_t *title = ui_label(content, s_title);
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    if (s_body[0]) {
        lv_obj_set_style_text_font(content, UI_FONT_SMALL, 0);
        lv_obj_set_style_text_font(title, UI_FONT_NORMAL, 0);
    }
    if (s_body[0]) {
        ui_label(content, s_body);
    }
    if (s_url[0]) {
        lv_obj_t *code = lv_qrcode_create(content);
        lv_qrcode_set_size(code, 120);
        lv_qrcode_set_dark_color(code, lv_color_black());
        lv_qrcode_set_light_color(code, lv_color_white());
        lv_qrcode_update(code, s_url, (uint32_t)strlen(s_url));
        // A light border helps cameras on the dark background.
        lv_obj_set_style_border_color(code, lv_color_white(), 0);
        lv_obj_set_style_border_width(code, 5, 0);
    }
    lv_obj_t *button = ui_button(content, STR_BACK, close_detail, NULL);
    lv_obj_add_event_cb(button, key, LV_EVENT_KEY, NULL);
    // Focusing the button must not scroll the text away.
    lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
}
