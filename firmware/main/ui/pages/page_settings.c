// Settings tab, station, filter, display and advanced pages, and the first two wizard steps.
#include <string.h>

#include "assets/icons.h"
#include "net.h"
#include "pages.h"
#include "settings_store.h"
#include "strings_de.h"
#include "tabs.h"
#include "text.h"
#include "theme.h"
#include "ui.h"

// Only one page exists at a time, so they share the working copy and the widgets.
static settings_t s_settings;
static lv_obj_t *s_first, *s_second, *s_error;
static lv_obj_t *s_bands[SETTINGS_BAND_COUNT], *s_modes[SETTINGS_MODE_COUNT];

static void go(lv_event_t *event)
{
    ui_show((page_t)(uintptr_t)lv_event_get_user_data(event));
}

static bool save_and_apply(void)
{
    if (settings_store_save(&s_settings) != ESP_OK) {
        lv_label_set_text(s_error, STR_SAVE_FAILED);
        return false;
    }
    net_settings_changed();
    return true;
}

// Copies the trimmed text of an input field.
static void input_value(lv_obj_t *input, char *out, size_t size)
{
    const char *text = lv_textarea_get_text(input);
    while (*text == ' ') {
        text++;
    }
    text_copy(out, size, text);
    size_t length = strlen(out);
    while (length && out[length - 1] == ' ') {
        out[--length] = '\0';
    }
}

// ---- settings tab

// A tile with an icon, two per row.
static void menu_button(lv_obj_t *parent, const lv_image_dsc_t *icon, const char *text,
                        page_t page)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_add_event_cb(button, go, LV_EVENT_CLICKED, (void *)(uintptr_t)page);
    lv_obj_set_size(button, UI_WIDE ? 149 : 148, UI_WIDE ? 90 : 60);
    lv_obj_set_flex_flow(button, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(button, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(button, 4, 0);
    ui_icon(button, icon, UI_COLOR_ACCENT);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    tabs_add_focus(button);
}

static void create_menu(lv_obj_t *body)
{
    lv_obj_add_flag(body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(body, 8, 0);
    lv_obj_set_style_pad_row(body, 8, 0);
    lv_obj_set_style_pad_column(body, 8, 0);
    menu_button(body, &icon_menu_station, STR_MENU_STATION, PAGE_STATION);
    menu_button(body, &icon_menu_wifi, STR_MENU_WIFI, PAGE_WIFI);
    menu_button(body, &icon_menu_filter, STR_MENU_FILTER, PAGE_FILTER);
    menu_button(body, &icon_menu_display, STR_MENU_DISPLAY, PAGE_DISPLAY);
    menu_button(body, &icon_menu_advanced, STR_MENU_ADVANCED, PAGE_ADVANCED);
    menu_button(body, &icon_menu_hwtest, STR_MENU_HWTEST, PAGE_HWTEST);
    menu_button(body, &icon_menu_update, STR_MENU_UPDATE, PAGE_UPDATE);
}

const tab_t tab_settings = {
    .name = STR_PAGE_SETTINGS,
    .topic = TOPIC_COUNT,
    .create = create_menu,
};

// ---- station and wizard

// Reads and validates one field into the working copy.
static bool take_callsign(lv_obj_t *input)
{
    char value[sizeof(s_settings.callsign)];
    input_value(input, value, sizeof(value));
    if (!settings_normalize_callsign(value)) {
        lv_label_set_text(s_error, STR_BAD_CALLSIGN);
        return false;
    }
    memcpy(s_settings.callsign, value, sizeof(value));
    return true;
}

static bool take_locator(lv_obj_t *input)
{
    char value[sizeof(s_settings.locator)];
    input_value(input, value, sizeof(value));
    if (!settings_normalize_locator(value)) {
        lv_label_set_text(s_error, STR_BAD_LOCATOR);
        return false;
    }
    memcpy(s_settings.locator, value, sizeof(value));
    return true;
}

static void save_station(lv_event_t *event)
{
    if (take_callsign(s_first) && take_locator(s_second) && save_and_apply()) {
        ui_show(PAGE_MAIN);
    }
}

void page_station_create(lv_obj_t *content)
{
    settings_store_get(&s_settings);
    s_first = ui_input(content, STR_CALLSIGN, s_settings.callsign,
                       sizeof(s_settings.callsign) - 1, save_station);
    s_second = ui_input(content, STR_LOCATOR, s_settings.locator, sizeof(s_settings.locator) - 1,
                        save_station);
    s_error = ui_error_label(content);
    lv_obj_t *row = ui_row(content);
    ui_button(row, STR_SAVE, save_station, NULL);
    ui_button(row, STR_BACK, go, (void *)(uintptr_t)PAGE_MAIN);
}

static void wizard_callsign_done(lv_event_t *event)
{
    // The locator step saves both, so keep the callsign until then.
    if (take_callsign(s_first)) {
        ui_show(PAGE_WIZARD_LOCATOR);
    }
}

void page_wizard_callsign_create(lv_obj_t *content)
{
    if (!ui_wizard()) {
        settings_store_get(&s_settings);
        ui_wizard_set(true);
    }
    ui_label(content, STR_WIZARD_CALLSIGN);
    s_first = ui_input(content, STR_CALLSIGN, s_settings.callsign,
                       sizeof(s_settings.callsign) - 1, wizard_callsign_done);
    s_error = ui_error_label(content);
    ui_button(content, STR_NEXT, wizard_callsign_done, NULL);
    // Reachable even if keyboard input does not work yet.
    ui_button(content, STR_MENU_HWTEST, go, (void *)(uintptr_t)PAGE_HWTEST);
}

static void wizard_locator_done(lv_event_t *event)
{
    if (take_locator(s_first) && save_and_apply()) {
        ui_show(PAGE_WIFI);
    }
}

void page_wizard_locator_create(lv_obj_t *content)
{
    ui_label(content, STR_WIZARD_LOCATOR);
    s_first = ui_input(content, STR_LOCATOR, s_settings.locator, sizeof(s_settings.locator) - 1,
                       wizard_locator_done);
    s_error = ui_error_label(content);
    lv_obj_t *row = ui_row(content);
    ui_button(row, STR_NEXT, wizard_locator_done, NULL);
    ui_button(row, STR_BACK, go, (void *)(uintptr_t)PAGE_WIZARD_CALLSIGN);
}

// ---- filter

static void save_filter(lv_event_t *event)
{
    char prefixes[sizeof(s_settings.prefixes)];
    input_value(s_first, prefixes, sizeof(prefixes));
    if (!settings_normalize_prefixes(prefixes)) {
        lv_label_set_text(s_error, STR_BAD_PREFIXES);
        return;
    }
    memcpy(s_settings.prefixes, prefixes, sizeof(prefixes));
    s_settings.band_mask = 0;
    for (int i = 0; i < SETTINGS_BAND_COUNT; i++) {
        if (lv_obj_has_state(s_bands[i], LV_STATE_CHECKED)) {
            s_settings.band_mask |= (uint16_t)(1u << i);
        }
    }
    s_settings.mode_mask = 0;
    for (int i = 0; i < SETTINGS_MODE_COUNT; i++) {
        if (lv_obj_has_state(s_modes[i], LV_STATE_CHECKED)) {
            s_settings.mode_mask |= (uint8_t)(1u << i);
        }
    }
    if (save_and_apply()) {
        ui_show(PAGE_MAIN);
    }
}

void page_filter_create(lv_obj_t *content)
{
    lv_obj_set_style_text_font(content, UI_FONT_SMALL, 0);  // 19 boxes on one page
    settings_store_get(&s_settings);
    ui_label(content, STR_FILTER_BANDS);
    lv_obj_t *bands = ui_row(content);
    for (int i = 0; i < SETTINGS_BAND_COUNT; i++) {
        s_bands[i] =
            ui_checkbox(bands, settings_band_names[i], s_settings.band_mask & (1u << i));
    }
    ui_label(content, STR_FILTER_MODES);
    lv_obj_t *modes = ui_row(content);
    for (int i = 0; i < SETTINGS_MODE_COUNT; i++) {
        s_modes[i] =
            ui_checkbox(modes, settings_mode_names[i], s_settings.mode_mask & (1u << i));
    }
    s_first = ui_input(content, STR_FILTER_PREFIXES, s_settings.prefixes,
                       sizeof(s_settings.prefixes) - 1, save_filter);
    s_error = ui_error_label(content);
    lv_obj_t *row = ui_row(content);
    ui_button(row, STR_SAVE, save_filter, NULL);
    ui_button(row, STR_BACK, go, (void *)(uintptr_t)PAGE_MAIN);
}

// ---- display and alarm

static void preview_brightness(lv_event_t *event)
{
    board_backlight_set((uint8_t)lv_slider_get_value(lv_event_get_target_obj(event)));
}

static void save_display(lv_event_t *event)
{
    s_settings.brightness = (uint8_t)lv_slider_get_value(s_first);
    s_settings.alarm = lv_obj_has_state(s_second, LV_STATE_CHECKED);
    if (save_and_apply()) {
        ui_show(PAGE_MAIN);
    }
}

static void cancel_display(lv_event_t *event)
{
    settings_store_get(&s_settings);
    board_backlight_set(s_settings.brightness);
    ui_show(PAGE_MAIN);
}

void page_display_create(lv_obj_t *content)
{
    settings_store_get(&s_settings);
    ui_label(content, STR_BRIGHTNESS);
    s_first = lv_slider_create(content);
    lv_slider_set_range(s_first, SETTINGS_MIN_BRIGHTNESS, 100);
    lv_slider_set_value(s_first, s_settings.brightness, LV_ANIM_OFF);
    lv_obj_set_width(s_first, LV_PCT(90));
    lv_obj_set_style_margin_all(s_first, 8, 0);
    lv_obj_add_event_cb(s_first, preview_brightness, LV_EVENT_VALUE_CHANGED, NULL);
    s_second = ui_checkbox(content, STR_ALARM, s_settings.alarm);
    s_error = ui_error_label(content);
    lv_obj_t *row = ui_row(content);
    ui_button(row, STR_SAVE, save_display, NULL);
    ui_button(row, STR_BACK, cancel_display, NULL);
}

// ---- advanced

static void save_advanced(lv_event_t *event)
{
    char timezone[sizeof(s_settings.timezone)];
    char broker[sizeof(s_settings.broker_uri)];
    input_value(s_first, timezone, sizeof(timezone));
    input_value(s_second, broker, sizeof(broker));
    if (!settings_valid_timezone(timezone)) {
        lv_label_set_text(s_error, STR_BAD_TIMEZONE);
        return;
    }
    if (!settings_valid_broker_uri(broker)) {
        lv_label_set_text(s_error, STR_BAD_BROKER);
        return;
    }
    memcpy(s_settings.timezone, timezone, sizeof(timezone));
    memcpy(s_settings.broker_uri, broker, sizeof(broker));
    if (save_and_apply()) {
        ui_show(PAGE_MAIN);
    }
}

void page_advanced_create(lv_obj_t *content)
{
    settings_store_get(&s_settings);
    s_first = ui_input(content, STR_TIMEZONE, s_settings.timezone,
                       sizeof(s_settings.timezone) - 1, save_advanced);
    s_second = ui_input(content, STR_BROKER, s_settings.broker_uri,
                        sizeof(s_settings.broker_uri) - 1, save_advanced);
    s_error = ui_error_label(content);
    lv_obj_t *row = ui_row(content);
    ui_button(row, STR_SAVE, save_advanced, NULL);
    ui_button(row, STR_BACK, go, (void *)(uintptr_t)PAGE_MAIN);
}
