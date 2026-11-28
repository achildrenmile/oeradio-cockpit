// Solar indices and band conditions.
#include <stdio.h>

#include "calc.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "theme.h"
#include "ui.h"

#define ROWS 4

static lv_obj_t *s_sfi, *s_k, *s_a, *s_small, *s_vhf, *s_hint;
static lv_obj_t *s_name[ROWS], *s_day[ROWS], *s_night[ROWS];
static solar_msg_t *s_data;
static lv_obj_t *s_body;

static lv_obj_t *label(lv_obj_t *parent, const char *text, int x, int y, const lv_font_t *font)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, text);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_text_font(obj, font, 0);
    return obj;
}

static lv_obj_t *traffic_light(lv_obj_t *parent, int x, int y)
{
    lv_obj_t *obj = label(parent, "", x, y, UI_FONT_SMALL);
    lv_obj_set_size(obj, 80, 16);
    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(obj, lv_color_black(), 0);
    lv_obj_set_style_radius(obj, 4, 0);
    lv_obj_set_style_pad_top(obj, 1, 0);
    return obj;
}

static void show_condition(lv_obj_t *obj, condition_t condition)
{
    lv_label_set_text(obj, condition == COND_GOOD   ? STR_COND_GOOD
                           : condition == COND_FAIR ? STR_COND_FAIR
                                                    : STR_COND_POOR);
    lv_obj_set_style_bg_color(obj,
                              condition == COND_GOOD   ? UI_COLOR_GOOD
                              : condition == COND_FAIR ? UI_COLOR_FAIR
                                                       : UI_COLOR_POOR,
                              0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

static void show_value(lv_obj_t *obj, bool present, int value, lv_color_t color)
{
    if (present) {
        lv_label_set_text_fmt(obj, "%d", value);
        lv_obj_set_style_text_color(obj, color, 0);
    } else {
        lv_label_set_text(obj, STR_NONE);
        lv_obj_set_style_text_color(obj, UI_COLOR_MUTED, 0);
    }
}

static void optional(char *out, size_t size, bool present, int value)
{
    if (present) {
        snprintf(out, size, "%d", value);
    } else {
        snprintf(out, size, STR_NONE);
    }
}

static void refresh(bool data)
{
    if (!data || !s_data || !store_get(TOPIC_SOLAR, s_data)) {
        return;
    }
    lv_obj_add_flag(s_hint, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_body, LV_OBJ_FLAG_HIDDEN);

    const solar_msg_t *solar = s_data;
    show_value(s_sfi, true, solar->sfi,
               solar->sfi >= 120  ? UI_COLOR_GOOD
               : solar->sfi >= 90 ? UI_COLOR_FAIR
                                  : UI_COLOR_POOR);
    show_value(s_k, solar->has_k, solar->k,
               solar->k >= 5   ? UI_COLOR_POOR
               : solar->k >= 4 ? UI_COLOR_FAIR
                               : UI_COLOR_GOOD);
    show_value(s_a, solar->has_a, solar->a,
               solar->a >= 30   ? UI_COLOR_POOR
               : solar->a >= 15 ? UI_COLOR_FAIR
                                : UI_COLOR_GOOD);

    for (int i = 0; i < ROWS; i++) {
        const bool present = i < (int)solar->band_count;
        lv_label_set_text(s_name[i], present ? solar->bands[i].band : "");
        if (present) {
            show_condition(s_day[i], solar->bands[i].day);
            show_condition(s_night[i], solar->bands[i].night);
        }
        lv_obj_set_flag(s_day[i], LV_OBJ_FLAG_HIDDEN, !present);
        lv_obj_set_flag(s_night[i], LV_OBJ_FLAG_HIDDEN, !present);
    }

    char wind[12], ssn[12];
    optional(wind, sizeof(wind), solar->has_wind, solar->wind);
    optional(ssn, sizeof(ssn), solar->has_ssn, solar->ssn);
    lv_label_set_text_fmt(s_small, STR_BAND_SMALL_FMT, solar->has_xray ? solar->xray : STR_NONE,
                          wind, ssn);
    char es[64];
    calc_displayable(es, sizeof(es), solar->es_eu);
    lv_label_set_text_fmt(s_vhf, STR_BAND_VHF_FMT, solar->aurora ? STR_YES : STR_NO, es);
}

static void create(lv_obj_t *body)
{
    if (!s_data) {
        s_data = lv_malloc(sizeof(*s_data));
    }
    s_hint = label(body, STR_WAITING, 8, 8, UI_FONT_NORMAL);

    s_body = lv_obj_create(body);
    lv_obj_remove_style_all(s_body);
    lv_obj_set_size(s_body, LV_PCT(100), LV_PCT(100));
    lv_obj_remove_flag(s_body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_body, LV_OBJ_FLAG_HIDDEN);

    static const char *const names[] = {STR_BAND_SFI, STR_BAND_K, STR_BAND_A};
    lv_obj_t **const values[] = {&s_sfi, &s_k, &s_a};
    for (int i = 0; i < 3; i++) {
        const int x = 16 + i * 108;
        label(s_body, names[i], x, 2, UI_FONT_SMALL);
        *values[i] = label(s_body, "", x, 16, UI_FONT_LARGE);
    }
    label(s_body, STR_BAND_HEADER, 16, 52, UI_FONT_SMALL);
    label(s_body, STR_BAND_DAY, 140, 52, UI_FONT_SMALL);
    label(s_body, STR_BAND_NIGHT, 232, 52, UI_FONT_SMALL);
    for (int i = 0; i < ROWS; i++) {
        const int y = 70 + i * 20;
        s_name[i] = label(s_body, "", 16, y + 1, UI_FONT_SMALL);
        s_day[i] = traffic_light(s_body, 112, y);
        s_night[i] = traffic_light(s_body, 212, y);
    }
    s_small = label(s_body, "", 16, 154, UI_FONT_SMALL);
    s_vhf = label(s_body, "", 16, 170, UI_FONT_SMALL);
    // HAMQSL asks to be credited.
    lv_obj_t *source = label(s_body, STR_BAND_SOURCE, 16, 186, UI_FONT_SMALL);
    lv_obj_set_style_text_color(source, UI_COLOR_MUTED, 0);
}

const tab_t tab_band = {
    .name = STR_PAGE_BAND,
    .topic = TOPIC_SOLAR,
    .interval_s = 3600,
    .create = create,
    .refresh = refresh,
};
