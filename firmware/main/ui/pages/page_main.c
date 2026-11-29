// The seven tabs: swipe, trackball left/right or the keys 1-7 and "s".
#include <time.h>

#include "calc.h"
#include "net.h"
#include "pages.h"
#include "settings_store.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "theme.h"
#include "ui.h"

#define PAGE_PAUSE_MS 250  // one trackball flick turns one page
#define MAX_FOCUS 8

static const tab_t *const s_tabs[TAB_COUNT] = {&tab_clock, &tab_band, &tab_pota,    &tab_dx,
                                               &tab_mesh,  &tab_news, &tab_settings};

typedef struct {
    lv_obj_t *tile, *stale, *body;
    uint32_t version;
} tile_t;

static tile_t s_tiles[TAB_COUNT];
static lv_obj_t *s_tileview;
static lv_obj_t *s_sink;  // takes keys and clicks on pages without own focus widgets
static lv_obj_t *s_focus[MAX_FOCUS];
static int s_focus_count;
static settings_t s_settings;
static int64_t s_minute;
static int s_built;  // the one tab that exists with UI_LOW_MEMORY, else -1

void *tabs_buffer(size_t size)
{
    if (!UI_LOW_MEMORY) {
        return lv_malloc(size);
    }
    static void *shared;
    LV_ASSERT(size <= sizeof(topic_data_t));
    if (!shared) {
        shared = lv_malloc(sizeof(topic_data_t));
    }
    return shared;
}

const settings_t *tabs_settings(void)
{
    return &s_settings;
}

int64_t tabs_now(void)
{
    net_status_t status;
    net_status_get(&status);
    return status.time_valid ? (int64_t)time(NULL) : 0;
}

static void focus_current(void)
{
    const tab_id_t tab = ui_tab();
    lv_group_remove_all_objs(ui_group());
    if (tab == TAB_SETTINGS) {
        for (int i = 0; i < s_focus_count; i++) {
            lv_group_add_obj(ui_group(), s_focus[i]);
        }
    } else {
        lv_group_add_obj(ui_group(), s_sink);
    }
    ui_set_title(s_tabs[tab]->name);
}

static void create_body(int index)
{
    tile_t *tile = &s_tiles[index];
    tile->version = 0;
    tile->body = lv_obj_create(tile->tile);
    lv_obj_remove_style_all(tile->body);
    lv_obj_set_width(tile->body, LV_PCT(100));
    lv_obj_set_flex_grow(tile->body, 1);
    lv_obj_remove_flag(tile->body, LV_OBJ_FLAG_SCROLLABLE);
}

static void mark_stale(int index, int64_t now);

static void fill_tab(int index)
{
    const tab_t *tab = s_tabs[index];
    tab->create(s_tiles[index].body);
    s_tiles[index].version = tab->topic < TOPIC_COUNT ? store_version(tab->topic) : 0;
    if (tab->refresh) {
        tab->refresh(true);
    }
    mark_stale(index, tabs_now());
}

// With little memory: replace the previous tab by the one that is about to be shown.
static void show_tab(int index)
{
    if (!UI_LOW_MEMORY || s_built == index) {
        return;
    }
    if (s_built >= 0) {
        lv_obj_delete_async(s_tiles[s_built].body);  // may be the sender of the event
        create_body(s_built);
        s_focus_count = 0;
    }
    s_built = index;
    fill_tab(index);
}

static void go_to(int tab, lv_anim_enable_t animate)
{
    if (tab < 0 || tab >= TAB_COUNT) {
        return;
    }
    ui_set_tab((tab_id_t)tab);
    show_tab(tab);
    lv_tileview_set_tile_by_index(s_tileview, tab, 0, animate);
    focus_current();
}

static void swiped(lv_event_t *event)
{
    const lv_obj_t *tile = lv_tileview_get_tile_active(s_tileview);
    for (int i = 0; i < TAB_COUNT; i++) {
        if (s_tiles[i].tile == tile && i != (int)ui_tab()) {
            ui_set_tab((tab_id_t)i);
            show_tab(i);
            focus_current();
        }
    }
}

static void key(lv_event_t *event)
{
    const uint32_t code = lv_event_get_key(event);
    if (code >= '1' && code < '1' + TAB_COUNT) {
        go_to((int)(code - '1'), LV_ANIM_ON);
    } else if (code == 's' || code == 'S') {
        go_to(TAB_SETTINGS, LV_ANIM_ON);
    } else if (code == 'u' || code == 'U') {
        ui_show(PAGE_UPDATE);
    }
}

static void sink_clicked(lv_event_t *event)
{
    const tab_t *tab = s_tabs[ui_tab()];
    if (tab->activate) {
        tab->activate();
    }
}

void tabs_add_focus(lv_obj_t *obj)
{
    if (s_focus_count < MAX_FOCUS) {
        s_focus[s_focus_count++] = obj;
        lv_obj_add_event_cb(obj, key, LV_EVENT_KEY, NULL);
        lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    }
}

bool page_main_navigate(int dx, int dy)
{
    static uint32_t turned_at;

    if (ui_page() == PAGE_DETAIL) {
        page_detail_scroll(dy);
        return true;
    }
    if (ui_page() != PAGE_MAIN || !s_tileview) {
        return false;  // forms use the trackball to move the focus
    }
    if (dx && lv_tick_elaps(turned_at) >= PAGE_PAUSE_MS) {
        turned_at = lv_tick_get();
        go_to(ui_tab() + (dx > 0 ? 1 : -1), LV_ANIM_ON);
    } else if (dy) {
        if (ui_tab() == TAB_SETTINGS) {
            if (dy > 0) {
                lv_group_focus_next(ui_group());
            } else {
                lv_group_focus_prev(ui_group());
            }
        } else if (s_tabs[ui_tab()]->move) {
            s_tabs[ui_tab()]->move(dy > 0 ? 1 : -1);
        }
    }
    return true;
}

// Dims data older than three intervals and says how old it is.
static void mark_stale(int index, int64_t now)
{
    const tab_t *tab = s_tabs[index];
    tile_t *tile = &s_tiles[index];
    int64_t ts = 0;
    bool stale = false;
    if (tab->topic < TOPIC_COUNT && now && store_timestamp(tab->topic, &ts)) {
        stale = calc_stale(now, ts, tab->interval_s);
    }
    if (stale) {
        const time_t when = (time_t)ts;
        struct tm utc;
        gmtime_r(&when, &utc);
        lv_label_set_text_fmt(tile->stale, STR_STALE_FMT, utc.tm_hour, utc.tm_min);
        lv_obj_remove_flag(tile->stale, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(tile->stale, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_style_opa(tile->body, stale ? LV_OPA_50 : LV_OPA_COVER, 0);
}

static void refresh(lv_timer_t *timer)
{
    const int64_t now = tabs_now();
    const bool new_minute = now / 60 != s_minute;
    s_minute = now / 60;

    for (int i = 0; i < TAB_COUNT; i++) {
        if (UI_LOW_MEMORY && i != s_built) {
            continue;
        }
        const tab_t *tab = s_tabs[i];
        const uint32_t version = tab->topic < TOPIC_COUNT ? store_version(tab->topic) : 0;
        const bool data = version != s_tiles[i].version;
        s_tiles[i].version = version;
        // The clock runs on its own, the others redraw on new data and for the ages.
        if (tab->refresh && (data || new_minute || i == TAB_CLOCK)) {
            tab->refresh(data);
        }
        if (data || new_minute) {
            mark_stale(i, now);
        }
    }
}

void page_main_create(lv_obj_t *content)
{
    settings_store_get(&s_settings);
    s_focus_count = 0;
    s_minute = -1;
    s_built = -1;

    s_sink = lv_obj_create(content);
    lv_obj_remove_style_all(s_sink);
    lv_obj_set_size(s_sink, 0, 0);
    // Neither editable nor scrollable, so an encoder click is delivered as a click.
    lv_obj_remove_flag(s_sink, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_sink, key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(s_sink, sink_clicked, LV_EVENT_CLICKED, NULL);

    s_tileview = lv_tileview_create(content);
    lv_obj_set_size(s_tileview, UI_WIDTH, UI_CONTENT_HEIGHT);
    lv_obj_set_style_bg_color(s_tileview, UI_COLOR_BG, 0);
    lv_obj_set_scrollbar_mode(s_tileview, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(s_tileview, swiped, LV_EVENT_VALUE_CHANGED, NULL);

    for (int i = 0; i < TAB_COUNT; i++) {
        tile_t *tile = &s_tiles[i];
        tile->version = 0;
        tile->tile = lv_tileview_add_tile(s_tileview, i, 0, LV_DIR_HOR);
        lv_obj_set_flex_flow(tile->tile, LV_FLEX_FLOW_COLUMN);
        lv_obj_remove_flag(tile->tile, LV_OBJ_FLAG_SCROLLABLE);

        tile->stale = lv_label_create(tile->tile);
        lv_obj_set_width(tile->stale, LV_PCT(100));
        lv_obj_set_style_text_color(tile->stale, UI_COLOR_FAIR, 0);
        lv_obj_set_style_text_font(tile->stale, UI_FONT_SMALL, 0);
        lv_obj_set_style_text_align(tile->stale, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_flag(tile->stale, LV_OBJ_FLAG_HIDDEN);

        create_body(i);
        if (!UI_LOW_MEMORY) {
            s_tabs[i]->create(tile->body);
        }
    }
    lv_obj_update_layout(s_tileview);
    go_to(ui_tab(), LV_ANIM_OFF);
    ui_page_timer(refresh, 500);
}
