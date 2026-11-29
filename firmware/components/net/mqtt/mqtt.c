// Read only MQTT client with its own reconnect schedule.
// One task controls the client; the esp-mqtt event handler only reports to it.
#include <stdatomic.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "sdkconfig.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "net_internal.h"
#include "settings_store.h"
#include "store.h"

#define KEEPALIVE_S 45  // below the 100 s WebSocket idle timeout of Cloudflare
#define STABLE_US (60 * 1000000LL)

typedef enum {
    CMD_NET_UP, CMD_NET_DOWN, CMD_SETTINGS, CMD_CONNECTED, CMD_DISCONNECTED, CMD_PAUSE, CMD_RESUME
} command_t;

// Events carry the number of the client they came from: stopping a client may still deliver
// its "connected", which must not count for the next one.
typedef struct {
    command_t command;
    unsigned client;
} message_t;

#ifdef CONFIG_SPIRAM
#define BUFFER_CAPS MALLOC_CAP_SPIRAM
#else
#define BUFFER_CAPS MALLOC_CAP_8BIT
#endif

static const char *TAG = "mqtt";

static QueueHandle_t s_queue;
static assembler_t s_assembler;
static char s_client_id[32];
static atomic_bool s_connected;
static _Atomic int64_t s_retry_at_us;  // 0 if no attempt is scheduled

// Control task state
static esp_mqtt_client_handle_t s_client;
static char s_uri[sizeof(((settings_t *)0)->broker_uri)];
static bool s_network;
static bool s_started;
static bool s_paused;  // an update needs the memory
static atomic_uint s_client_number;  // changes whenever a client is destroyed
static unsigned s_attempt;
static int64_t s_connected_since_us;

static void post_from(command_t command, unsigned client)
{
    const message_t message = {.command = command, .client = client};
    if (xQueueSend(s_queue, &message, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "command queue full");
    }
}

static void post(command_t command)
{
    post_from(command, 0);  // not about a particular client
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    esp_mqtt_event_handle_t event = data;
    const unsigned client = (unsigned)(uintptr_t)arg;
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "connected");
        esp_mqtt_client_subscribe_single(event->client, MODEL_TOPIC_PREFIX "#", 1);
        post_from(CMD_CONNECTED, client);
        break;
    case MQTT_EVENT_DISCONNECTED:
        post_from(CMD_DISCONNECTED, client);
        break;
    case MQTT_EVENT_DATA:
        switch (assembler_feed(&s_assembler, event->topic, event->topic_len, event->data,
                               event->data_len, event->current_data_offset,
                               event->total_data_len)) {
        case ASSEMBLER_COMPLETE:
            store_ingest(s_assembler.topic, s_assembler.topic_length, s_assembler.buffer,
                         s_assembler.total);
            break;
        case ASSEMBLER_TOO_LARGE:
            ESP_LOGW(TAG, "message of %d bytes dropped (limit %d)", event->total_data_len,
                     MODEL_MAX_MESSAGE);
            break;
        default:
            break;
        }
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGW(TAG, "error type %d", event->error_handle->error_type);
        break;
    default:
        break;
    }
}

static void destroy_client(void)
{
    if (!s_client) {
        return;
    }
    if (s_started) {
        esp_mqtt_client_stop(s_client);
        s_started = false;
    }
    esp_mqtt_client_destroy(s_client);
    s_client = NULL;
    atomic_fetch_add(&s_client_number, 1);
    atomic_store(&s_connected, false);
    atomic_store(&s_retry_at_us, 0);
}

static void create_client(void)
{
    const esp_mqtt_client_config_t config = {
        .broker.address.uri = s_uri,
        .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,
        .credentials.client_id = s_client_id,
        .session.keepalive = KEEPALIVE_S,
        .network.disable_auto_reconnect = true,
        .network.timeout_ms = 15000,
        .buffer.size = 2048,  // larger messages arrive in fragments
        .task.stack_size = 8192,
    };
    s_client = esp_mqtt_client_init(&config);
    if (!s_client ||
        esp_mqtt_client_register_event(
            s_client, ESP_EVENT_ANY_ID, on_event,
            (void *)(uintptr_t)atomic_load(&s_client_number)) != ESP_OK) {
        ESP_LOGE(TAG, "client init failed for %s", s_uri);
        destroy_client();
    }
}

static void schedule_retry(void)
{
    const uint32_t delay = backoff_ms(s_attempt++, esp_random());
    ESP_LOGI(TAG, "reconnect in %u ms (attempt %u)", (unsigned)delay, s_attempt);
    atomic_store(&s_retry_at_us, esp_timer_get_time() + delay * 1000LL);
}

static void connect_now(void)
{
    atomic_store(&s_retry_at_us, 0);
    if (s_paused || atomic_load(&s_connected)) {
        return;
    }
    if (!s_client) {
        create_client();
    }
    if (!s_client) {
        return;
    }
    if (!s_started) {
        s_started = esp_mqtt_client_start(s_client) == ESP_OK;
        if (!s_started) {
            schedule_retry();
        }
    } else if (esp_mqtt_client_reconnect(s_client) != ESP_OK) {
        schedule_retry();  // the client had not finished closing
    }
}

static void handle(message_t message)
{
    static settings_t settings;
    const command_t command = message.command;
    if ((command == CMD_CONNECTED || command == CMD_DISCONNECTED) &&
        message.client != atomic_load(&s_client_number)) {
        return;  // from a client that is gone
    }
    switch (command) {
    case CMD_NET_UP:
        s_network = true;
        s_attempt = 0;
        if (s_paused) {
            break;
        }
        // Spread the first attempt a little, many devices may return at once.
        atomic_store(&s_retry_at_us, esp_timer_get_time() + (esp_random() % 2000) * 1000LL);
        break;
    case CMD_NET_DOWN:
        s_network = false;
        atomic_store(&s_retry_at_us, 0);
        if (atomic_load(&s_connected)) {
            esp_mqtt_client_disconnect(s_client);  // do not wait for the keepalive
        }
        break;
    case CMD_SETTINGS:
        settings_store_get(&settings);
        if (strcmp(settings.broker_uri, s_uri) != 0) {
            strlcpy(s_uri, settings.broker_uri, sizeof(s_uri));
            destroy_client();
            s_attempt = 0;
            if (s_network) {
                connect_now();
            }
        }
        break;
    case CMD_CONNECTED:
        atomic_store(&s_connected, true);
        atomic_store(&s_retry_at_us, 0);
        s_connected_since_us = esp_timer_get_time();
        break;
    case CMD_DISCONNECTED:
        // Reset the backoff only after a stable connection.
        if (atomic_exchange(&s_connected, false) &&
            esp_timer_get_time() - s_connected_since_us > STABLE_US) {
            s_attempt = 0;
        }
        ESP_LOGW(TAG, "disconnected");
        if (s_network && !s_paused) {
            schedule_retry();
        }
        break;
    case CMD_PAUSE:
        s_paused = true;
        destroy_client();
        break;
    case CMD_RESUME:
        s_paused = false;
        s_attempt = 0;
        if (s_network) {
            connect_now();
        }
        break;
    }
}

static void control_task(void *arg)
{
    while (true) {
        const int64_t retry_at = atomic_load(&s_retry_at_us);
        TickType_t wait = portMAX_DELAY;
        if (retry_at) {
            const int64_t left = retry_at - esp_timer_get_time();
            wait = left > 0 ? pdMS_TO_TICKS(left / 1000) + 1 : 0;
        }
        message_t message;
        if (xQueueReceive(s_queue, &message, wait) == pdTRUE) {
            handle(message);
        } else if (s_network && retry_at && esp_timer_get_time() >= retry_at) {
            connect_now();
        }
    }
}

esp_err_t net_mqtt_start(void)
{
    s_queue = xQueueCreate(8, sizeof(message_t));
    char *buffer = heap_caps_malloc(MODEL_MAX_MESSAGE, BUFFER_CAPS);
    if (!s_queue || !buffer) {
        return ESP_ERR_NO_MEM;
    }
    assembler_init(&s_assembler, buffer, MODEL_MAX_MESSAGE);

    static settings_t settings;
    settings_store_get(&settings);
    strlcpy(s_uri, settings.broker_uri, sizeof(s_uri));

    // Client IDs are broker wide: the random part keeps others from guessing the ID
    // and disconnecting this device.
    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(s_client_id, sizeof(s_client_id), "oec-%02x%02x%02x-%08x", mac[3], mac[4], mac[5],
             (unsigned)esp_random());

    return xTaskCreate(control_task, "mqtt_ctl", 4096, NULL, 5, NULL) == pdPASS ? ESP_OK
                                                                                : ESP_ERR_NO_MEM;
}

void net_mqtt_network_up(void)
{
    post(CMD_NET_UP);
}

void net_mqtt_network_down(void)
{
    post(CMD_NET_DOWN);
}

void net_mqtt_settings_changed(void)
{
    post(CMD_SETTINGS);
}

void net_mqtt_pause(bool pause)
{
    post(pause ? CMD_PAUSE : CMD_RESUME);
}

void net_mqtt_status(net_status_t *out)
{
    out->mqtt_connected = atomic_load(&s_connected);
    const int64_t retry_at = atomic_load(&s_retry_at_us);
    if (retry_at) {
        const int64_t left = retry_at - esp_timer_get_time();
        out->mqtt_retry_in_s = left > 0 ? (int)(left / 1000000) + 1 : 0;
    }
}
