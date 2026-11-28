// POTA spots, filtered on the device, with Austrian activations highlighted.
#include <stdio.h>
#include <string.h>

#include "calc.h"
#include "list.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "ui.h"

static const int s_widths[] = {UI_WIDE ? 132 : 88, UI_WIDE ? 108 : 72, UI_WIDE ? 96 : 60,
                               UI_WIDE ? 72 : 50, UI_WIDE ? 72 : 50};

static pota_msg_t *s_data;
static list_t s_list;
static lv_obj_t *s_hint;
static uint8_t s_shown[POTA_MAX_SPOTS];  // list row -> spot
static int64_t s_selected_id;

static void frequency(char *out, size_t size, int32_t khz)
{
    snprintf(out, size, "%d.%03d", (int)(khz / 1000), (int)(khz % 1000));
}

// The first row stays "the top", so new spots do not drag the view along.
static void remember(void)
{
    if (s_list.rows) {
        s_selected_id = s_list.selected ? s_data->spots[s_shown[s_list.selected]].id : -1;
    }
}

static void activate_row(int row)
{
    const pota_spot_t *spot = &s_data->spots[s_shown[row]];
    remember();
    char title[96], park[256], comment[200], body[700], age[8];
    calc_displayable(title, sizeof(title), spot->activator);
    calc_displayable(park, sizeof(park), spot->park);
    calc_displayable(comment, sizeof(comment), spot->comment);
    calc_age(age, sizeof(age), tabs_now() ? tabs_now() : s_data->head.ts, spot->t);
    snprintf(body, sizeof(body), STR_POTA_DETAIL_FMT, spot->ref, park, (int)spot->freq_khz,
             spot->band, spot->mode, spot->loc[0] ? spot->loc : STR_NONE, spot->spotter, age,
             comment);
    ui_show_detail(title, body, "");
}

static void fill(void)
{
    const settings_t *settings = tabs_settings();
    const int64_t now = tabs_now() ? tabs_now() : s_data->head.ts;
    int rows = 0;
    int selected = 0;
    for (size_t i = 0; i < s_data->count; i++) {
        const pota_spot_t *spot = &s_data->spots[i];
        if (calc_spot_visible(settings->band_mask, settings->mode_mask, settings->prefixes,
                              spot->band, spot->freq_khz, spot->mode, spot->activator)) {
            if (spot->id == s_selected_id) {
                selected = rows;
            }
            s_shown[rows++] = (uint8_t)i;
        }
    }
    list_set_rows(&s_list, rows);
    for (int row = 0; row < rows; row++) {
        const pota_spot_t *spot = &s_data->spots[s_shown[row]];
        char mhz[16], age[8], call[48];
        frequency(mhz, sizeof(mhz), spot->freq_khz);
        calc_age(age, sizeof(age), now, spot->t);
        calc_displayable(call, sizeof(call), spot->activator);
        list_set_cell(&s_list, row, 0, call);
        list_set_cell(&s_list, row, 1, spot->ref);
        list_set_cell(&s_list, row, 2, mhz);
        list_set_cell(&s_list, row, 3, spot->mode);
        list_set_cell(&s_list, row, 4, age);
        s_list.highlight[row] =
            strncmp(spot->activator, "OE", 2) == 0 || strncmp(spot->ref, "AT-", 3) == 0;
    }
    list_select(&s_list, selected);
    lv_label_set_text(s_hint, s_data->count ? STR_NOTHING_MATCHES : STR_NO_ENTRIES);
    lv_obj_set_flag(s_hint, LV_OBJ_FLAG_HIDDEN, rows > 0);
}

static void refresh(bool data)
{
    if (s_data && store_get(TOPIC_POTA, s_data)) {
        fill();
    }
}


static void move(int delta)
{
    list_move(&s_list, delta);
    remember();
}

static void activate(void)
{
    if (s_list.rows) {
        activate_row(s_list.selected);
    }
}

static void create(lv_obj_t *body)
{
    if (!s_data) {
        s_data = tabs_buffer(sizeof(*s_data));
    }
    list_create(&s_list, body, s_widths, 5, activate_row);
    s_hint = ui_label(body, STR_WAITING);
    lv_obj_align(s_hint, LV_ALIGN_TOP_LEFT, 8, 8);
}

const tab_t tab_pota = {
    .name = STR_PAGE_POTA,
    .topic = TOPIC_POTA,
    .interval_s = 90,
    .create = create,
    .refresh = refresh,
    .move = move,
    .activate = activate,
};
