// Installed version, channel and the update itself. Installing needs the button or "u".
#include <string.h>

#include "esp_app_desc.h"
#include "net.h"
#include "ota.h"
#include "pages.h"
#include "settings_store.h"
#include "strings_de.h"
#include "theme.h"
#include "ui.h"

static lv_obj_t *s_state, *s_bar, *s_beta, *s_check, *s_install;

static void back(lv_event_t *event)
{
    ui_show(PAGE_MAIN);
}

static void check_now(lv_event_t *event)
{
    ota_check();
}

static void install(lv_event_t *event)
{
    ota_install();
}

static void install_key(lv_event_t *event)
{
    const uint32_t code = lv_event_get_key(event);
    if (code == 'u' || code == 'U') {
        ota_install();
    }
}

static void channel_changed(lv_event_t *event)
{
    static settings_t settings;
    settings_store_get(&settings);
    settings.beta = lv_obj_has_state(s_beta, LV_STATE_CHECKED);
    if (settings_store_save(&settings) == ESP_OK) {
        ota_check();
    }
}

static void set_visible(lv_obj_t *obj, bool visible)
{
    lv_obj_set_flag(obj, LV_OBJ_FLAG_HIDDEN, !visible);
}

static void refresh(lv_timer_t *timer)
{
    ota_status_t status;
    ota_status_get(&status);
    switch (status.state) {
    case OTA_STATE_DISABLED:
        lv_label_set_text(s_state, STR_UPDATE_DISABLED);
        break;
    case OTA_STATE_IDLE:
        lv_label_set_text(s_state, STR_UPDATE_IDLE);
        break;
    case OTA_STATE_CHECKING:
        lv_label_set_text(s_state, STR_UPDATE_CHECKING);
        break;
    case OTA_STATE_UP_TO_DATE:
        lv_label_set_text(s_state, STR_UPDATE_CURRENT);
        break;
    case OTA_STATE_AVAILABLE:
        lv_label_set_text_fmt(s_state, STR_UPDATE_AVAILABLE_FMT, status.version);
        break;
    case OTA_STATE_NEEDS_USB:
        lv_label_set_text_fmt(s_state, STR_UPDATE_NEEDS_USB_FMT, status.version);
        break;
    case OTA_STATE_CHECK_FAILED:
        lv_label_set_text(s_state, STR_UPDATE_CHECK_FAILED);
        break;
    case OTA_STATE_DOWNLOADING:
        lv_label_set_text_fmt(s_state, STR_UPDATE_LOADING_FMT, status.version, status.percent);
        break;
    case OTA_STATE_INSTALL_FAILED:
        lv_label_set_text(s_state, STR_UPDATE_FAILED);
        break;
    case OTA_STATE_RESTARTING:
        lv_label_set_text(s_state, STR_UPDATE_RESTARTING);
        break;
    }
    const bool busy =
        status.state == OTA_STATE_DOWNLOADING || status.state == OTA_STATE_RESTARTING;
    set_visible(s_bar, busy);
    lv_bar_set_value(s_bar, status.percent, LV_ANIM_OFF);
    set_visible(s_check, !busy && status.state != OTA_STATE_DISABLED);
    set_visible(s_install, status.state == OTA_STATE_AVAILABLE ||
                               status.state == OTA_STATE_INSTALL_FAILED);
}

void page_update_create(lv_obj_t *content)
{
    static settings_t settings;
    settings_store_get(&settings);

    lv_obj_t *installed = ui_label(content, "");
    lv_label_set_text_fmt(installed, STR_UPDATE_INSTALLED_FMT,
                          esp_app_get_description()->version);
    s_state = ui_label(content, "");
    lv_obj_set_style_text_color(s_state, UI_COLOR_ACCENT, 0);
    s_bar = lv_bar_create(content);
    lv_obj_set_size(s_bar, LV_PCT(100), 10);
    s_beta = ui_checkbox(content, STR_UPDATE_BETA, settings.beta);
    lv_obj_add_event_cb(s_beta, channel_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *row = ui_row(content);
    s_install = ui_button(row, STR_UPDATE_INSTALL, install, NULL);
    s_check = ui_button(row, STR_UPDATE_CHECK, check_now, NULL);
    lv_obj_t *leave = ui_button(row, STR_BACK, back, NULL);
    lv_obj_t *const focusable[] = {s_beta, s_install, s_check, leave};
    for (size_t i = 0; i < sizeof(focusable) / sizeof(focusable[0]); i++) {
        lv_obj_add_event_cb(focusable[i], install_key, LV_EVENT_KEY, NULL);
    }
    ui_page_timer(refresh, 300);
}
