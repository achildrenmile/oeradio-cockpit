#include "statusbar.h"

#include <time.h>

#include "net.h"
#include "settings_store.h"
#include "store.h"
#include "strings_de.h"
#include "theme.h"
#include "ui.h"

static lv_obj_t *s_call, *s_title, *s_wifi, *s_mqtt, *s_time, *s_battery;
static char s_page_name[24];

static void set_color(lv_obj_t *label, lv_color_t color)
{
    lv_obj_set_style_text_color(label, color, 0);
}

static const char *battery_symbol(int percent)
{
    if (percent > 87) {
        return LV_SYMBOL_BATTERY_FULL;
    }
    if (percent > 62) {
        return LV_SYMBOL_BATTERY_3;
    }
    if (percent > 37) {
        return LV_SYMBOL_BATTERY_2;
    }
    return percent > 12 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
}

static void refresh(lv_timer_t *timer)
{
    static unsigned ticks;
    static settings_t settings;
    net_status_t status;
    net_status_get(&status);
    settings_store_get(&settings);
    lv_label_set_text(s_call, settings.callsign);

    lv_label_set_text(s_wifi, LV_SYMBOL_WIFI);
    set_color(s_wifi, status.wifi != WIFI_STATE_CONNECTED ? UI_COLOR_POOR
                      : status.rssi < -75                 ? UI_COLOR_FAIR
                                                          : UI_COLOR_GOOD);

    // The middle shows the page name, unless there is something to report.
    if (store_update_recommended()) {
        lv_label_set_text(s_title, STR_BAR_UPDATE);
        set_color(s_title, UI_COLOR_FAIR);
    } else if (status.mqtt_connected && store_server_offline()) {
        lv_label_set_text(s_title, STR_BAR_SERVER_OFFLINE);
        set_color(s_title, UI_COLOR_FAIR);
    } else {
        lv_label_set_text(s_title, s_page_name);
        set_color(s_title, UI_COLOR_ACCENT);
    }

    if (status.mqtt_connected) {
        lv_label_set_text(s_mqtt, LV_SYMBOL_OK);
        set_color(s_mqtt, UI_COLOR_GOOD);
    } else {
        if (status.mqtt_retry_in_s > 0) {
            lv_label_set_text_fmt(s_mqtt, STR_BAR_RETRY_FMT, status.mqtt_retry_in_s);
        } else {
            lv_label_set_text(s_mqtt, LV_SYMBOL_CLOSE);
        }
        set_color(s_mqtt, UI_COLOR_POOR);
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
        const int millivolts = board_battery_mv();
        lv_label_set_text(
            s_battery, millivolts ? battery_symbol(board_battery_percent(millivolts)) : "");
    }
}

static lv_obj_t *item(lv_obj_t *bar, int x, int width, lv_text_align_t align)
{
    lv_obj_t *label = lv_label_create(bar);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_obj_set_size(label, width, 16);
    lv_obj_set_pos(label, x, 2);
    lv_obj_set_style_text_align(label, align, 0);
    lv_label_set_text(label, "");
    return label;
}

void statusbar_create(void)
{
    lv_obj_t *bar = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, UI_WIDTH, UI_BAR_HEIGHT);
    lv_obj_set_style_bg_color(bar, UI_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(bar, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(bar, UI_COLOR_TEXT, 0);

    s_call = item(bar, 4, 72, LV_TEXT_ALIGN_LEFT);
    s_title = item(bar, 78, 108, LV_TEXT_ALIGN_CENTER);
    s_wifi = item(bar, 188, 18, LV_TEXT_ALIGN_CENTER);
    s_mqtt = item(bar, 208, 44, LV_TEXT_ALIGN_CENTER);
    s_time = item(bar, 254, 42, LV_TEXT_ALIGN_RIGHT);
    s_battery = item(bar, 299, 20, LV_TEXT_ALIGN_RIGHT);
    lv_timer_create(refresh, 500, NULL);
}

void statusbar_set_title(const char *title)
{
    lv_snprintf(s_page_name, sizeof(s_page_name), "%s", title);
    if (s_title) {
        lv_label_set_text(s_title, s_page_name);
    }
}
