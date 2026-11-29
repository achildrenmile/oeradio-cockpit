#include "statusbar.h"

#include <time.h>

#include "assets/icons.h"
#include "branding.h"
#include "net.h"
#include "ota.h"
#include "settings_store.h"
#include "store.h"
#include "strings_de.h"
#include "theme.h"
#include "ui.h"

#define TEXT_Y 4
#define NAME_WIDTH (UI_WIDE ? 86 : 0)  // "oeradio.at" next to the mark
#define CALL_X (32 + NAME_WIDTH)
#define TITLE_X (UI_WIDE ? 190 : 93)
#define TITLE_WIDTH (UI_WIDE ? 150 : 101)
#define RIGHT(x) (UI_WIDTH - 320 + (x))  // positions relative to the right edge

static lv_obj_t *s_call, *s_page_icon, *s_title, *s_wifi, *s_mqtt, *s_retry, *s_time, *s_battery;
static lv_obj_t *s_segment[TAB_COUNT];
static char s_page_name[24];

static const lv_image_dsc_t *const s_page_icons[TAB_COUNT] = {
    &icon_page_clock, &icon_page_band, &icon_page_pota,     &icon_page_dx,
    &icon_page_mesh,  &icon_page_news, &icon_page_settings,
};

static void set_color(lv_obj_t *label, lv_color_t color)
{
    lv_obj_set_style_text_color(label, color, 0);
}

// Icon and name of the current page, centred together.
static void show_title(const char *text, lv_color_t color)
{
    lv_label_set_text(s_title, text);
    set_color(s_title, color);
    // Forms and the hardware test belong to the settings, a detail view to its tab.
    const bool tab = ui_page() == PAGE_MAIN || ui_page() == PAGE_DETAIL;
    ui_icon_set(s_page_icon, s_page_icons[tab ? ui_tab() : TAB_SETTINGS], color);
}

// The middle shows the page name, unless there is something to report.
static void refresh_title(const net_status_t *status)
{
    ota_status_t ota;
    ota_status_get(&ota);
    if (status->wifi_rejected) {
        show_title(STR_BAR_WIFI_REJECTED, UI_COLOR_POOR);
    } else if (ota.state == OTA_STATE_AVAILABLE && ui_page() != PAGE_UPDATE) {
        show_title(UI_WIDE ? STR_BAR_OTA_WIDE : STR_BAR_OTA, UI_COLOR_FAIR);
    } else if (store_update_recommended()) {
        show_title(STR_BAR_UPDATE, UI_COLOR_FAIR);
    } else if (status->mqtt_connected && store_server_offline()) {
        show_title(STR_BAR_SERVER_OFFLINE, UI_COLOR_FAIR);
    } else {
        show_title(s_page_name, UI_COLOR_ACCENT);
    }
}

// Where the current page sits among the swipeable ones.
static void refresh_position(void)
{
    for (int i = 0; i < TAB_COUNT; i++) {
        lv_obj_set_flag(s_segment[i], LV_OBJ_FLAG_HIDDEN, ui_page() != PAGE_MAIN);
        lv_obj_set_style_bg_color(s_segment[i],
                                  i == (int)ui_tab() ? UI_COLOR_ACCENT : UI_COLOR_SURFACE_HI, 0);
    }
}

static void refresh_wifi(const net_status_t *status)
{
    if (status->wifi != WIFI_STATE_CONNECTED) {
        ui_icon_set(s_wifi, &icon_wifi_off, UI_COLOR_POOR);
        return;
    }
    const lv_image_dsc_t *icon = status->rssi >= -60   ? &icon_wifi_3
                                 : status->rssi >= -70 ? &icon_wifi_2
                                 : status->rssi >= -80 ? &icon_wifi_1
                                                       : &icon_wifi_0;
    ui_icon_set(s_wifi, icon, status->rssi < -75 ? UI_COLOR_FAIR : UI_COLOR_TEXT);
}

static void refresh_battery(void)
{
    const int millivolts = board_battery_mv();
    if (!millivolts) {
        lv_obj_add_flag(s_battery, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    const int percent = board_battery_percent(millivolts);
    const lv_image_dsc_t *icon = percent > 70   ? &icon_battery_3
                                 : percent > 40 ? &icon_battery_2
                                 : percent > 15 ? &icon_battery_1
                                                : &icon_battery_0;
    ui_icon_set(s_battery, icon, percent > 15 ? UI_COLOR_TEXT : UI_COLOR_POOR);
    lv_obj_remove_flag(s_battery, LV_OBJ_FLAG_HIDDEN);
}

// For boards without keys: a tap on the title leads to the offered update.
static void title_clicked(lv_event_t *event)
{
    ota_status_t ota;
    ota_status_get(&ota);
    if (ota.state == OTA_STATE_AVAILABLE && ui_page() == PAGE_MAIN) {
        ui_show(PAGE_UPDATE);
    }
}

static void refresh(lv_timer_t *timer)
{
    static unsigned ticks;
    static settings_t settings;
    net_status_t status;
    net_status_get(&status);
    settings_store_get(&settings);
    lv_label_set_text(s_call, settings.callsign);
    refresh_title(&status);
    refresh_position();
    refresh_wifi(&status);

    ui_icon_set(s_mqtt, status.mqtt_connected ? &icon_cloud_on : &icon_cloud_off,
                status.mqtt_connected ? UI_COLOR_GOOD : UI_COLOR_POOR);
    if (!status.mqtt_connected && status.mqtt_retry_in_s > 0) {
        lv_label_set_text_fmt(s_retry, STR_BAR_RETRY_FMT, status.mqtt_retry_in_s);
    } else {
        lv_label_set_text(s_retry, "");
    }

    if (status.time_valid) {
        const time_t now = time(NULL);
        struct tm utc;
        gmtime_r(&now, &utc);
        lv_label_set_text_fmt(s_time, STR_BAR_TIME_FMT, utc.tm_hour, utc.tm_min);
    } else {
        lv_label_set_text(s_time, STR_BAR_NO_TIME);
    }

    if (ticks++ % 30 == 0) {
        refresh_battery();
    }
}

static lv_obj_t *text(lv_obj_t *bar, int x, int width, lv_text_align_t align)
{
    lv_obj_t *label = lv_label_create(bar);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_obj_set_size(label, width, 16);
    lv_obj_set_pos(label, x, TEXT_Y);
    lv_obj_set_style_text_align(label, align, 0);
    lv_label_set_text(label, "");
    return label;
}

void statusbar_create(void)
{
    lv_obj_t *bar = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, UI_WIDTH, UI_BAR_HEIGHT);
    lv_obj_set_style_bg_color(bar, UI_COLOR_HEADER, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(bar, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(bar, UI_COLOR_TEXT, 0);

    lv_obj_align(branding_mark(bar), LV_ALIGN_LEFT_MID, 3, -1);
    const char *site = branding_name();
    if (UI_WIDE && site[0]) {
        lv_obj_t *name = text(bar, 32, NAME_WIDTH, LV_TEXT_ALIGN_LEFT);
        lv_label_set_text(name, site);
        set_color(name, UI_COLOR_ACCENT);
    }
    s_call = text(bar, site[0] ? CALL_X : 32, 62, LV_TEXT_ALIGN_LEFT);
    set_color(s_call, UI_COLOR_MUTED);

    lv_obj_t *middle = lv_obj_create(bar);
    lv_obj_remove_style_all(middle);
    lv_obj_set_pos(middle, TITLE_X, 0);
    lv_obj_set_size(middle, TITLE_WIDTH, UI_BAR_HEIGHT - 2);
    lv_obj_set_flex_flow(middle, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(middle, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(middle, 3, 0);
    lv_obj_add_flag(middle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(middle, 12);  // the bar is only 24 px high
    lv_obj_add_event_cb(middle, title_clicked, LV_EVENT_CLICKED, NULL);
    s_page_icon = ui_icon(middle, s_page_icons[0], UI_COLOR_ACCENT);
    lv_image_set_scale(s_page_icon, LV_SCALE_NONE * 4 / 5);  // 20 px icon, 16 px bar text
    lv_obj_set_size(s_page_icon, 16, 16);
    lv_image_set_inner_align(s_page_icon, LV_IMAGE_ALIGN_CENTER);
    s_title = lv_label_create(middle);
    lv_label_set_text(s_title, s_page_name);

    s_wifi = ui_icon(bar, &icon_wifi_off, UI_COLOR_POOR);
    lv_obj_set_pos(s_wifi, RIGHT(194), 3);
    s_mqtt = ui_icon(bar, &icon_cloud_off, UI_COLOR_POOR);
    lv_obj_set_pos(s_mqtt, RIGHT(213), 3);
    s_retry = text(bar, RIGHT(231), 22, LV_TEXT_ALIGN_LEFT);
    set_color(s_retry, UI_COLOR_POOR);
    s_time = text(bar, RIGHT(258), 40, LV_TEXT_ALIGN_RIGHT);
    s_battery = ui_icon(bar, &icon_battery_3, UI_COLOR_TEXT);
    lv_obj_set_pos(s_battery, RIGHT(300), 2);

    for (int i = 0; i < TAB_COUNT; i++) {
        s_segment[i] = lv_obj_create(bar);
        lv_obj_remove_style_all(s_segment[i]);
        lv_obj_set_pos(s_segment[i], i * UI_WIDTH / TAB_COUNT, UI_BAR_HEIGHT - 2);
        lv_obj_set_size(s_segment[i], UI_WIDTH / TAB_COUNT - 1, 2);
        lv_obj_set_style_bg_opa(s_segment[i], LV_OPA_COVER, 0);
    }
    lv_timer_create(refresh, 500, NULL);
}

void statusbar_set_title(const char *title)
{
    lv_snprintf(s_page_name, sizeof(s_page_name), "%s", title);
    if (s_title) {
        lv_label_set_text(s_title, s_page_name);
        refresh(NULL);
    }
}
