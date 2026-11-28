// DX cluster spots, filtered on the device.
#include <stdio.h>
#include <string.h>

#include "calc.h"
#include "list.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "ui.h"

static const int s_widths[] = {UI_WIDE ? 120 : 82, UI_WIDE ? 90 : 60, UI_WIDE ? 60 : 40,
                               UI_WIDE ? 140 : 88, UI_WIDE ? 70 : 50};

static dx_msg_t *s_data;
static list_t s_list;
static lv_obj_t *s_hint;
static uint8_t s_shown[DX_MAX_SPOTS];  // list row -> spot
// The aggregator keeps one spot per station and band, which identifies the selection.
static char s_selected_dx[16], s_selected_band[8];

// The first row stays "the newest", so new spots do not drag the view along.
static void remember(void)
{
    if (s_list.rows) {
        const dx_spot_t *spot = &s_data->spots[s_shown[s_list.selected]];
        strcpy(s_selected_dx, s_list.selected ? spot->dx : "");
        strcpy(s_selected_band, spot->band);
    }
}

static void activate_row(int row)
{
    remember();
    const dx_spot_t *spot = &s_data->spots[s_shown[row]];
    char dxcc[96], comment[200], body[500], age[8];
    calc_displayable(dxcc, sizeof(dxcc), spot->dxcc);
    calc_displayable(comment, sizeof(comment), spot->comment);
    calc_age(age, sizeof(age), tabs_now() ? tabs_now() : s_data->head.ts, spot->t);
    snprintf(body, sizeof(body), STR_DX_DETAIL_FMT, dxcc, (int)spot->freq_khz, spot->band,
             spot->mode, spot->de, age, comment);
    ui_show_detail(spot->dx, body, "");
}

static void fill(void)
{
    const settings_t *settings = tabs_settings();
    const int64_t now = tabs_now() ? tabs_now() : s_data->head.ts;
    int rows = 0;
    int selected = 0;
    for (size_t i = 0; i < s_data->count; i++) {
        const dx_spot_t *spot = &s_data->spots[i];
        if (calc_spot_visible(settings->band_mask, settings->mode_mask, settings->prefixes,
                              spot->band, spot->freq_khz, spot->mode, spot->dx)) {
            if (strcmp(spot->dx, s_selected_dx) == 0 && strcmp(spot->band, s_selected_band) == 0) {
                selected = rows;
            }
            s_shown[rows++] = (uint8_t)i;
        }
    }
    list_set_rows(&s_list, rows);
    for (int row = 0; row < rows; row++) {
        const dx_spot_t *spot = &s_data->spots[s_shown[row]];
        char mhz[16], age[8], dxcc[96];
        snprintf(mhz, sizeof(mhz), "%d.%03d", (int)(spot->freq_khz / 1000),
                 (int)(spot->freq_khz % 1000));
        calc_age(age, sizeof(age), now, spot->t);
        calc_displayable(dxcc, sizeof(dxcc), spot->dxcc);
        list_set_cell(&s_list, row, 0, spot->dx);
        list_set_cell(&s_list, row, 1, mhz);
        list_set_cell(&s_list, row, 2, spot->mode);
        list_set_cell(&s_list, row, 3, dxcc);
        list_set_cell(&s_list, row, 4, age);
    }
    list_select(&s_list, selected);
    lv_label_set_text(s_hint, s_data->count ? STR_NOTHING_MATCHES : STR_NO_ENTRIES);
    lv_obj_set_flag(s_hint, LV_OBJ_FLAG_HIDDEN, rows > 0);
}

static void refresh(bool data)
{
    if (s_data && store_get(TOPIC_DX, s_data)) {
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

const tab_t tab_dx = {
    .name = STR_PAGE_DX,
    .topic = TOPIC_DX,
    .interval_s = 15,
    .create = create,
    .refresh = refresh,
    .move = move,
    .activate = activate,
};
