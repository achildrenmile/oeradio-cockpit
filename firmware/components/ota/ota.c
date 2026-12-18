// One task owns checking and installing, the rest only reads the status.
#include "ota.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/base64.h"
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"
#include "net.h"
#include "sdkconfig.h"
#include "settings_store.h"

#ifdef CONFIG_IDF_TARGET_ESP32
#define BOARD_NAME "touchdown"
// Without PSRAM there is no room for a second TLS connection next to MQTT.
#define PAUSE_MQTT 1
#define UPDATES 1
#elif defined(CONFIG_COCKPIT_BOARD_ES3C35P)
// No releases exist for this board, and the T-Deck image would leave it without a screen.
#define BOARD_NAME "es3c35p"
#define PAUSE_MQTT 0
#define UPDATES 0
#else
#define BOARD_NAME "tdeck"
#define PAUSE_MQTT 0
#define UPDATES 1
#endif

#define SECOND_US 1000000LL
#define FIRST_CHECK_US (20 * SECOND_US)  // let the first data arrive
#define INTERVAL_US (24 * 3600 * SECOND_US)
#define RETRY_US (3600 * SECOND_US)
#define HTTP_TIMEOUT_MS 15000

#define NOTIFY_CHECK 1u
#define NOTIFY_INSTALL 2u

static const char *TAG = "ota";

extern const char pubkey_start[] asm("_binary_ota_pubkey_pem_start");

static TaskHandle_t s_task;
static SemaphoreHandle_t s_mutex;
static ota_status_t s_status = {.state = OTA_STATE_DISABLED};
static ota_release_t s_release;  // task only, signature verified

static void set_state(ota_state_t state, const char *version, int percent)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_status.state = state;
    strlcpy(s_status.version, version, sizeof(s_status.version));
    s_status.percent = percent;
    xSemaphoreGive(s_mutex);
}

void ota_status_get(ota_status_t *out)
{
    if (!s_mutex) {
        *out = (ota_status_t){.state = OTA_STATE_DISABLED};
        return;
    }
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    *out = s_status;
    xSemaphoreGive(s_mutex);
}

void ota_check(void)
{
    if (s_task) {
        xTaskNotify(s_task, NOTIFY_CHECK, eSetBits);
    }
}

void ota_install(void)
{
    if (s_task) {
        xTaskNotify(s_task, NOTIFY_INSTALL, eSetBits);
    }
}

static bool url_allowed(const char *url)
{
#ifdef CONFIG_ESP_HTTPS_OTA_ALLOW_HTTP  // tests on the bench only
    if (strncmp(url, "http://", 7) == 0) {
        return true;
    }
#endif
    return strncmp(url, "https://", 8) == 0;
}

static esp_http_client_config_t http_config(const char *url)
{
    return (esp_http_client_config_t){
        .url = url,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .keep_alive_enable = true,
    };
}

// Reads a whole small document. Returns its length, 0 on any error.
static size_t download_text(const char *url, char *out, size_t size)
{
    const esp_http_client_config_t config = http_config(url);
    esp_http_client_handle_t client = url_allowed(url) ? esp_http_client_init(&config) : NULL;
    if (!client) {
        return 0;
    }
    size_t length = 0;
    if (esp_http_client_open(client, 0) == ESP_OK && esp_http_client_fetch_headers(client) >= 0 &&
        esp_http_client_get_status_code(client) == 200) {
        int got;
        while (length < size &&
               (got = esp_http_client_read(client, out + length, (int)(size - length))) > 0) {
            length += (size_t)got;
        }
        if (length == size || !esp_http_client_is_complete_data_received(client)) {
            length = 0;  // too large or cut off
        }
    } else {
        ESP_LOGW(TAG, "request failed, HTTP status %d", esp_http_client_get_status_code(client));
    }
    esp_http_client_cleanup(client);
    return length;
}

static bool signature_valid(const ota_release_t *release)
{
    char message[OTA_MESSAGE_MAX];
    const size_t length = ota_message(BOARD_NAME, release, message, sizeof(message));
    unsigned char signature[96], hash[32];
    size_t signature_length = 0;
    if (!length ||
        mbedtls_base64_decode(signature, sizeof(signature), &signature_length,
                              (const unsigned char *)release->signature,
                              strlen(release->signature)) != 0 ||
        mbedtls_sha256((const unsigned char *)message, length, hash, 0) != 0) {
        return false;
    }
    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    const bool ok =
        mbedtls_pk_parse_public_key(&key, (const unsigned char *)pubkey_start,
                                    strlen(pubkey_start) + 1) == 0 &&
        mbedtls_pk_can_do(&key, MBEDTLS_PK_ECDSA) &&
        mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash), signature,
                          signature_length) == 0;
    mbedtls_pk_free(&key);
    return ok;
}

static void pause_mqtt(bool pause)
{
    if (!PAUSE_MQTT) {
        return;
    }
    net_mqtt_pause(pause);
    if (pause) {
        vTaskDelay(pdMS_TO_TICKS(1500));  // until its buffers are free
    }
}

// True if the manifest of the channel could be read and trusted.
static bool check(void)
{
    static settings_t settings;
    settings_store_get(&settings);
    char url[sizeof(CONFIG_COCKPIT_OTA_URL) + 16];
    snprintf(url, sizeof(url), "%s/%s.json", CONFIG_COCKPIT_OTA_URL,
             settings.beta ? "beta" : "stable");

    set_state(OTA_STATE_CHECKING, "", 0);
    char *manifest = malloc(OTA_MANIFEST_MAX + 1);
    pause_mqtt(true);
    const size_t length = manifest ? download_text(url, manifest, OTA_MANIFEST_MAX + 1) : 0;
    pause_mqtt(false);
    const bool parsed = length && ota_manifest_parse(manifest, length, BOARD_NAME, &s_release);
    free(manifest);

    if (!parsed || !signature_valid(&s_release)) {
        ESP_LOGW(TAG, "%s: %s", url,
                 !length ? "not reachable" : parsed ? "wrong signature" : "invalid manifest");
        set_state(OTA_STATE_CHECK_FAILED, "", 0);
        return false;
    }
    const char *installed = esp_app_get_description()->version;
    const ota_decision_t decision = ota_decide(installed, &s_release);
    ESP_LOGI(TAG, "installed %s, offered %s, decision %d", installed, s_release.version,
             (int)decision);
    if (decision == OTA_NOT_NEWER) {
        set_state(OTA_STATE_UP_TO_DATE, "", 0);
    } else {
        set_state(decision == OTA_NEWER ? OTA_STATE_AVAILABLE : OTA_STATE_NEEDS_USB,
                  s_release.version, 0);
    }
    return true;
}

// The signature covers size and hash, so compare them with what ended up in flash.
static bool written_image_matches(const esp_partition_t *partition, int written)
{
    if (written != (int)s_release.size || s_release.size > partition->size) {
        return false;
    }
    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    unsigned char chunk[512], hash[32];
    bool ok = mbedtls_sha256_starts(&sha, 0) == 0;
    for (uint32_t offset = 0; ok && offset < s_release.size; offset += sizeof(chunk)) {
        const size_t part = s_release.size - offset < sizeof(chunk) ? s_release.size - offset
                                                                    : sizeof(chunk);
        ok = esp_partition_read(partition, offset, chunk, part) == ESP_OK &&
             mbedtls_sha256_update(&sha, chunk, part) == 0;
    }
    ok = ok && mbedtls_sha256_finish(&sha, hash) == 0;
    mbedtls_sha256_free(&sha);
    char hex[65];
    for (int i = 0; ok && i < 32; i++) {
        snprintf(hex + 2 * i, 3, "%02x", hash[i]);
    }
    return ok && strcmp(hex, s_release.sha256) == 0;
}

static bool download_and_switch(void)
{
    const esp_partition_t *partition = esp_ota_get_next_update_partition(NULL);
    const esp_http_client_config_t http = http_config(s_release.url);
    const esp_https_ota_config_t config = {.http_config = &http};
    esp_https_ota_handle_t handle = NULL;
    if (!partition || !url_allowed(s_release.url) || s_release.size > partition->size ||
        esp_https_ota_begin(&config, &handle) != ESP_OK) {
        ESP_LOGE(TAG, "cannot start the download");
        return false;
    }

    esp_app_desc_t image;
    esp_err_t err = esp_https_ota_get_img_desc(handle, &image);
    if (err == ESP_OK && strcmp(image.version, s_release.version) != 0) {
        ESP_LOGE(TAG, "image says version %s", image.version);
        err = ESP_FAIL;
    }
    if (err == ESP_OK) {
        int shown = -1;
        do {
            err = esp_https_ota_perform(handle);
            const int read = esp_https_ota_get_image_len_read(handle);
            const int percent = (int)(read * 100LL / s_release.size);
            if (read > (int)s_release.size) {
                err = ESP_ERR_INVALID_SIZE;
            } else if (percent != shown) {
                shown = percent;
                set_state(OTA_STATE_DOWNLOADING, s_release.version, percent);
            }
        } while (err == ESP_ERR_HTTPS_OTA_IN_PROGRESS);
    }
    if (err != ESP_OK || !esp_https_ota_is_complete_data_received(handle) ||
        !written_image_matches(partition, esp_https_ota_get_image_len_read(handle))) {
        ESP_LOGE(TAG, "rejected: %s", err != ESP_OK ? esp_err_to_name(err)
                                                    : "image does not match the manifest");
        esp_https_ota_abort(handle);
        return false;
    }
    err = esp_https_ota_finish(handle);  // checks the image and makes it the boot partition
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "finish: %s", esp_err_to_name(err));
    }
    return err == ESP_OK;
}

static void install(void)
{
    set_state(OTA_STATE_DOWNLOADING, s_release.version, 0);
    pause_mqtt(true);
    if (download_and_switch()) {
        set_state(OTA_STATE_RESTARTING, s_release.version, 100);
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
    }
    pause_mqtt(false);
    set_state(OTA_STATE_INSTALL_FAILED, s_release.version, 0);
}

static bool pending_verification(void)
{
    esp_ota_img_states_t state;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
           state == ESP_OTA_IMG_PENDING_VERIFY;
}

static void ota_task(void *arg)
{
    // A new firmware is on probation: a restart before this point brings the old one back.
    bool unconfirmed = pending_verification();
    const bool enabled = UPDATES && strstr(pubkey_start, "BEGIN PUBLIC KEY") != NULL;
    int64_t next_check_us = 0;  // 0 until the network worked once
    while (true) {
        uint32_t requests = 0;
        xTaskNotifyWait(0, UINT32_MAX, &requests, pdMS_TO_TICKS(1000));
        net_status_t net;
        net_status_get(&net);

        if (unconfirmed && net.wifi == WIFI_STATE_CONNECTED && net.mqtt_connected) {
            if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
                ESP_LOGI(TAG, "new firmware confirmed");
                unconfirmed = false;
            }
        }
        // An unconfirmed firmware must not overwrite the one it may have to return to.
        if (!enabled || unconfirmed) {
            continue;
        }
        const bool online = net.wifi == WIFI_STATE_CONNECTED && net.time_valid;
        if (!next_check_us && online) {
            next_check_us = esp_timer_get_time() + FIRST_CHECK_US;
        }

        ota_status_t status;
        ota_status_get(&status);
        if (requests & NOTIFY_INSTALL) {
            if (online && (status.state == OTA_STATE_AVAILABLE ||
                           status.state == OTA_STATE_INSTALL_FAILED)) {
                install();
            }
        } else if ((requests & NOTIFY_CHECK) ||
                   (next_check_us && esp_timer_get_time() >= next_check_us)) {
            if (online) {
                next_check_us = esp_timer_get_time() + (check() ? INTERVAL_US : RETRY_US);
            } else if (requests & NOTIFY_CHECK) {
                set_state(OTA_STATE_CHECK_FAILED, "", 0);
            }
        }
    }
}

void ota_start(void)
{
    s_mutex = xSemaphoreCreateMutex();
    if (!s_mutex) {
        return;
    }
    if (strstr(pubkey_start, "BEGIN PUBLIC KEY")) {
        s_status.state = OTA_STATE_IDLE;
    } else {
        ESP_LOGW(TAG, "no public key in this build, updates are off");
    }
    // Runs also without a key: it confirms the image after an update.
    if (xTaskCreate(ota_task, "ota", 8192, NULL, 3, &s_task) != pdPASS) {
        ESP_LOGE(TAG, "task not started");
    }
}
