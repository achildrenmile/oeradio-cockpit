// Headlines of oeradio.at, the detail page shows the link as a QR code.
#include <time.h>

#include "calc.h"
#include "list.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "ui.h"

static const int s_widths[] = {UI_WIDTH - (UI_WIDE ? 60 : 50), UI_WIDE ? 60 : 50};

static news_msg_t *s_data;
static list_t s_list;
static lv_obj_t *s_hint;
static int s_selected;  // survives the detail page

static void activate_row(int row)
{
    char title[400];
    s_selected = row;
    calc_displayable(title, sizeof(title), s_data->items[row].title);
    ui_show_detail(title, "", s_data->items[row].url);
}

static void refresh(bool data)
{
    if (!s_data || !store_get(TOPIC_NEWS, s_data)) {
        return;
    }
    const int64_t now = tabs_now() ? tabs_now() : s_data->head.ts;
    list_set_rows(&s_list, (int)s_data->count);
    for (int row = 0; row < (int)s_data->count; row++) {
        char title[400], age[8];
        calc_displayable(title, sizeof(title), s_data->items[row].title);
        calc_age(age, sizeof(age), now, s_data->items[row].t);
        list_set_cell(&s_list, row, 0, title);
        list_set_cell(&s_list, row, 1, age);
    }
    list_select(&s_list, s_selected);
    lv_label_set_text(s_hint, STR_NO_ENTRIES);
    lv_obj_set_flag(s_hint, LV_OBJ_FLAG_HIDDEN, s_data->count > 0);
}

static void move(int delta)
{
    list_move(&s_list, delta);
    s_selected = s_list.selected;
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
    list_create(&s_list, body, s_widths, 2, activate_row);
    s_hint = ui_label(body, STR_WAITING);
    lv_obj_align(s_hint, LV_ALIGN_TOP_LEFT, 8, 8);
}

const tab_t tab_news = {
    .name = STR_PAGE_NEWS,
    .topic = TOPIC_NEWS,
    .interval_s = 1800,
    .create = create,
    .refresh = refresh,
    .move = move,
    .activate = activate,
};
