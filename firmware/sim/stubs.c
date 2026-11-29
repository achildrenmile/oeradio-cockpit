#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "parse.h"
#include "settings_store.h"
#include "sim.h"
#include "store.h"

time_t sim_now;
net_status_t sim_net;
settings_t sim_settings;
board_nav_handler_t sim_nav;
ota_status_t sim_ota = {.state = OTA_STATE_UP_TO_DATE};
int sim_ota_installs;

time_t __wrap_time(time_t *out)
{
    if (out) {
        *out = sim_now;
    }
    return sim_now;
}

const esp_app_desc_t *esp_app_get_description(void)
{
    static const esp_app_desc_t description = {.version = "simulator"};
    return &description;
}

// ---- board

void board_set_nav_handler(board_nav_handler_t handler)
{
    sim_nav = handler;
}

void board_backlight_set(uint8_t percent) {}
esp_err_t board_keyboard_backlight_set(uint8_t duty) { return ESP_OK; }
int board_battery_mv(void) { return 3980; }
int board_battery_percent(int millivolts) { return 82; }
uint32_t board_last_key(void) { return 0; }

void board_trackball_counts(board_trackball_counts_t *counts)
{
    memset(counts, 0, sizeof(*counts));
}

// ---- network

void net_status_get(net_status_t *out) { *out = sim_net; }
void net_settings_changed(void) {}
void net_scan_request(void) {}

size_t net_scan_results(wifi_ap_t *out, size_t max, uint32_t *generation)
{
    *generation = 0;
    return 0;
}

void net_mqtt_pause(bool pause) {}

// ---- updates

void ota_status_get(ota_status_t *out) { *out = sim_ota; }
void ota_check(void) {}
void ota_install(void) { sim_ota_installs++; }

// ---- settings

void settings_store_get(settings_t *out) { *out = sim_settings; }

esp_err_t settings_store_save(const settings_t *settings)
{
    sim_settings = *settings;
    return ESP_OK;
}

// ---- data store

static topic_data_t s_data[TOPIC_COUNT];
static uint32_t s_versions[TOPIC_COUNT];

bool sim_ingest(const char *name, const char *json)
{
    char topic[64];
    snprintf(topic, sizeof(topic), "%s%s", MODEL_TOPIC_PREFIX, name);
    const topic_t id = parse_topic(topic, strlen(topic));
    static topic_data_t parsed;
    if (id == TOPIC_COUNT || parse_message(id, json, strlen(json), &parsed) != PARSE_OK) {
        return false;
    }
    s_data[id] = parsed;
    s_versions[id]++;
    return true;
}

uint32_t store_version(topic_t topic) { return s_versions[topic]; }

bool store_get(topic_t topic, void *out)
{
    static const size_t sizes[TOPIC_COUNT] = {
        sizeof(status_msg_t), sizeof(solar_msg_t), sizeof(pota_msg_t),
        sizeof(dx_msg_t),     sizeof(mesh_msg_t),  sizeof(news_msg_t),
    };
    if (!s_versions[topic]) {
        return false;
    }
    memcpy(out, &s_data[topic], sizes[topic]);
    return true;
}

bool store_timestamp(topic_t topic, int64_t *ts)
{
    *ts = s_data[topic].status.head.ts;
    return s_versions[topic] > 0;
}

bool store_server_offline(void) { return s_data[TOPIC_STATUS].status.offline; }
bool store_update_recommended(void) { return false; }
