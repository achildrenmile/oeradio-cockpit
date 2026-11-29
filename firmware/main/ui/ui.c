#include "ui.h"

#include "branding.h"
#include "esp_app_desc.h"
#include "net.h"
#include "pages.h"
#include "settings_store.h"
#include "statusbar.h"
#include "strings_de.h"
#include "theme.h"

#define SPLASH_MS 1500
#define SPLASH_TOP ((BOARD_LCD_HEIGHT - 240) / 2)  // laid out for 240 px

static void (*const s_pages[PAGE_COUNT])(lv_obj_t *) = {
    [PAGE_MAIN] = page_main_create,
    [PAGE_DETAIL] = page_detail_create,
    [PAGE_STATION] = page_station_create,
    [PAGE_WIZARD_CALLSIGN] = page_wizard_callsign_create,
    [PAGE_WIZARD_LOCATOR] = page_wizard_locator_create,
    [PAGE_WIFI] = page_wifi_create,
    [PAGE_WIFI_ENTRY] = page_wifi_entry_create,
    [PAGE_WIFI_SCAN] = page_wifi_scan_create,
    [PAGE_WIFI_PASSWORD] = page_wifi_password_create,
    [PAGE_FILTER] = page_filter_create,
    [PAGE_DISPLAY] = page_display_create,
    [PAGE_ADVANCED] = page_advanced_create,
    [PAGE_HWTEST] = page_hwtest_create,
    [PAGE_UPDATE] = page_update_create,
};

static const board_t *s_board;
static lv_group_t *s_group;
static lv_timer_t *s_page_timer;
static lv_timer_t *s_splash_timer;
static lv_obj_t *s_screen;
static lv_obj_t *s_keyboard;  // on-screen, deleted with its screen
static page_t s_page, s_first;
static tab_id_t s_tab;
static bool s_wizard;

static const char *page_title(page_t page)
{
    switch (page) {
    case PAGE_DETAIL:
        return STR_PAGE_DETAIL;
    case PAGE_HWTEST:
        return STR_PAGE_HWTEST;
    case PAGE_UPDATE:
        return STR_PAGE_UPDATE;
    default:
        return STR_PAGE_SETTINGS;
    }
}

static void show_now(void *argument)
{
    s_page = (page_t)(uintptr_t)argument;
    if (s_page_timer) {
        lv_timer_delete(s_page_timer);
        s_page_timer = NULL;
    }
    lv_group_remove_all_objs(s_group);
    s_keyboard = NULL;

    lv_obj_t *old = s_screen;
    if (UI_LOW_MEMORY && old) {
        lv_obj_clean(old);  // never hold the widgets of two pages at once
    }
    s_screen = lv_obj_create(NULL);
    lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_screen, UI_COLOR_BG, 0);

    lv_obj_t *content = lv_obj_create(s_screen);
    lv_obj_remove_style_all(content);
    lv_obj_set_pos(content, 0, UI_BAR_HEIGHT);
    lv_obj_set_size(content, UI_WIDTH, UI_CONTENT_HEIGHT);
    if (s_page != PAGE_MAIN) {  // the main page sets its own title and layout
        lv_obj_set_style_pad_all(content, 8, 0);
        lv_obj_set_style_pad_row(content, 6, 0);
        lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
        ui_set_title(page_title(s_page));
    }

    s_pages[s_page](content);
    lv_screen_load(s_screen);
    if (old) {
        lv_obj_delete(old);
    }
}

void ui_show(page_t page)
{
    // An Enter press that caused the change must not click something on the new page.
    lv_indev_t *indev = lv_indev_active();
    if (indev) {
        lv_indev_wait_release(indev);
    }
    lv_async_call(show_now, (void *)(uintptr_t)page);
}

static void splash_done(lv_timer_t *timer)
{
    static unsigned elapsed;
    net_status_t status;
    net_status_get(&status);
    elapsed += 100;
    if (elapsed < SPLASH_MS && status.wifi != WIFI_STATE_CONNECTED) {
        return;
    }
    lv_timer_delete(s_splash_timer);
    statusbar_create();
    show_now((void *)(uintptr_t)s_first);
}

static void splash_create(void)
{
    static settings_t settings;
    settings_store_get(&settings);

    s_screen = lv_obj_create(NULL);
    lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_screen, UI_COLOR_BG, 0);
    branding_splash(s_screen);

    lv_obj_t *product = lv_label_create(s_screen);
    lv_label_set_text_fmt(product, "%s%s%s", branding_name(), branding_name()[0] ? " " : "",
                          STR_SPLASH_PRODUCT);
    lv_obj_set_style_text_font(product, UI_FONT_LARGE, 0);
    lv_obj_set_style_text_color(product, UI_COLOR_ACCENT, 0);
    lv_obj_align(product, LV_ALIGN_TOP_MID, 0, SPLASH_TOP + 140);
    lv_obj_t *greeting = lv_label_create(s_screen);
    if (settings.callsign[0]) {
        lv_label_set_text_fmt(greeting, STR_SPLASH_73_FMT, settings.callsign);
    } else {
        lv_label_set_text(greeting, STR_SPLASH_73);
    }
    lv_obj_align(greeting, LV_ALIGN_TOP_MID, 0, SPLASH_TOP + 180);
    lv_obj_t *version = lv_label_create(s_screen);
    lv_label_set_text(version, esp_app_get_description()->version);
    lv_obj_set_style_text_font(version, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(version, UI_COLOR_MUTED, 0);
    lv_obj_align(version, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_screen_load(s_screen);
}

void ui_start(const board_t *board, page_t first)
{
    s_board = board;
    s_first = first;
    ui_theme_init(board->display);
    s_group = lv_group_create();
    lv_group_set_default(s_group);
    if (board->keypad) {
        lv_indev_set_group(board->keypad, s_group);
    }
    if (board->encoder) {
        lv_indev_set_group(board->encoder, s_group);
    }
    board_set_nav_handler(page_main_navigate);
    splash_create();
    s_splash_timer = lv_timer_create(splash_done, 100, NULL);
}

const board_t *ui_board(void)
{
    return s_board;
}

lv_group_t *ui_group(void)
{
    return s_group;
}

page_t ui_page(void)
{
    return s_page;
}

tab_id_t ui_tab(void)
{
    return s_tab;
}

void ui_set_tab(tab_id_t tab)
{
    s_tab = tab;
}

void ui_set_title(const char *title)
{
    statusbar_set_title(title);
}

bool ui_wizard(void)
{
    return s_wizard;
}

void ui_wizard_set(bool active)
{
    s_wizard = active;
}

void ui_page_timer(lv_timer_cb_t callback, uint32_t period_ms)
{
    s_page_timer = lv_timer_create(callback, period_ms, NULL);
    lv_timer_ready(s_page_timer);
}

lv_obj_t *ui_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_text(label, text);
    return label;
}

lv_obj_t *ui_button(lv_obj_t *parent, const char *text, lv_event_cb_t clicked, void *user_data)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_add_event_cb(button, clicked, LV_EVENT_CLICKED, user_data);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    return button;
}

// The trackball must keep moving the focus, so text fields never enter encoder edit mode.
static void keep_navigating(lv_event_t *event)
{
    lv_group_t *group = lv_obj_get_group(lv_event_get_target_obj(event));
    if (group && lv_group_get_editing(group)) {
        lv_group_set_editing(group, false);
    }
}

// For boards without keys: a keyboard at the bottom while a field is being edited.
#define KEYBOARD_HEIGHT (BOARD_LCD_HEIGHT / 2)

static void hide_keyboard(lv_event_t *event)
{
    lv_obj_t *keyboard = lv_event_get_target_obj(event);
    lv_obj_set_style_pad_bottom(lv_obj_get_parent(lv_keyboard_get_textarea(keyboard)), 8, 0);
    lv_obj_delete_async(keyboard);
    s_keyboard = NULL;
}

static void show_keyboard(lv_event_t *event)
{
    lv_obj_t *input = lv_event_get_target_obj(event);
    if (!s_keyboard) {
        s_keyboard = lv_keyboard_create(lv_screen_active());
        lv_obj_set_size(s_keyboard, UI_WIDTH, KEYBOARD_HEIGHT);
        lv_obj_add_event_cb(s_keyboard, hide_keyboard, LV_EVENT_READY, NULL);
        lv_obj_add_event_cb(s_keyboard, hide_keyboard, LV_EVENT_CANCEL, NULL);
    }
    lv_keyboard_set_textarea(s_keyboard, input);
    // Room to scroll the field above the keyboard.
    lv_obj_set_style_pad_bottom(lv_obj_get_parent(input), KEYBOARD_HEIGHT, 0);
    lv_obj_update_layout(lv_obj_get_parent(input));
    lv_obj_scroll_to_view(input, LV_ANIM_OFF);
}

lv_obj_t *ui_input(lv_obj_t *parent, const char *caption, const char *value, uint32_t max_length,
                   lv_event_cb_t ready)
{
    if (caption[0]) {
        ui_label(parent, caption);
    }
    lv_obj_t *input = lv_textarea_create(parent);
    lv_textarea_set_one_line(input, true);
    lv_textarea_set_max_length(input, max_length);
    lv_textarea_set_text(input, value);
    lv_obj_set_width(input, LV_PCT(100));
    lv_obj_add_event_cb(input, keep_navigating, LV_EVENT_FOCUSED, NULL);
    if (!s_board->keypad) {
        lv_obj_add_event_cb(input, show_keyboard, LV_EVENT_CLICKED, NULL);
    }
    if (ready) {
        lv_obj_add_event_cb(input, ready, LV_EVENT_READY, NULL);
    }
    return input;
}

lv_obj_t *ui_checkbox(lv_obj_t *parent, const char *text, bool checked)
{
    lv_obj_t *box = lv_checkbox_create(parent);
    lv_checkbox_set_text(box, text);
    if (checked) {
        lv_obj_add_state(box, LV_STATE_CHECKED);
    }
    lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    return box;
}

lv_obj_t *ui_row(lv_obj_t *parent)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_gap(row, 8, 0);
    lv_obj_set_style_pad_all(row, 3, 0);  // room for the focus outline
    return row;
}

lv_obj_t *ui_column(lv_obj_t *parent)
{
    lv_obj_t *column = lv_obj_create(parent);
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    return column;
}

lv_obj_t *ui_error_label(lv_obj_t *parent)
{
    lv_obj_t *label = ui_label(parent, "");
    lv_obj_set_style_text_color(label, UI_COLOR_POOR, 0);
    return label;
}
