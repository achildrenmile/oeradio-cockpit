// Drives the UI with keys, trackball and touch, checks where it ends up and writes
// screenshots as PPM files. Usage: sim <data dir> <output dir>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "ui.h"

#define NOW 1795874700  // matches the timestamps in sim/data
#define HEIGHT BOARD_LCD_HEIGHT

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "%s:%d: check failed: %s (page %d, tab %d)\n",   \
                    __FILE__, __LINE__, #condition, ui_page(), ui_tab());    \
            exit(1);                                                         \
        }                                                                    \
    } while (0)

static uint16_t s_frame[UI_WIDTH * HEIGHT];
static const char *s_data_dir, *s_out_dir;

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    lv_display_flush_ready(display);  // direct mode: s_frame is the screen
}

// ---- input devices, mimicking components/board

static uint32_t s_key;
static bool s_key_pending, s_key_release;
static int s_enc_dx, s_enc_dy;
static bool s_click;
static lv_point_t s_touch;
static bool s_touching;

static void keypad_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    data->key = s_key;
    data->state = LV_INDEV_STATE_RELEASED;
    if (s_key_release) {
        s_key_release = false;
    } else if (s_key_pending) {
        s_key_pending = false;
        s_key_release = true;
        data->state = LV_INDEV_STATE_PRESSED;
    }
}

static void encoder_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    const int dx = s_enc_dx, dy = s_enc_dy;
    s_enc_dx = s_enc_dy = 0;
    data->enc_diff = (dx || dy) && sim_nav && sim_nav(dx, dy) ? 0 : dx + dy;
    data->state = s_click ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    data->point = s_touch;
    data->state = s_touching ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void run(unsigned ms)
{
    for (unsigned t = 0; t < ms; t += 5) {
        lv_tick_inc(5);
        lv_timer_handler();
    }
}

static void key(uint32_t code)
{
    s_key = code;
    s_key_pending = true;
    run(400);
}

static void type(const char *text)
{
    while (*text) {
        key((uint32_t)*text++);
    }
}

static void ball(int dx, int dy)
{
    s_enc_dx = dx;
    s_enc_dy = dy;
    run(400);
}

static void click(void)
{
    s_click = true;
    run(100);
    s_click = false;
    run(300);
}

static void tap(int x, int y)
{
    s_touch = (lv_point_t){x, y};
    s_touching = true;
    run(80);
    s_touching = false;
    run(400);
}

static void swipe(int from_x, int to_x)
{
    s_touching = true;
    for (int i = 0; i <= 10; i++) {
        s_touch = (lv_point_t){from_x + (to_x - from_x) * i / 10, 120};
        run(20);
    }
    s_touching = false;
    run(800);
}

static void shot(const char *name)
{
    run(600);
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(NULL);
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", s_out_dir, name);
    FILE *file = fopen(path, "wb");
    CHECK(file != NULL);
    fprintf(file, "P6\n%d %d\n255\n", UI_WIDTH, HEIGHT);
    for (int i = 0; i < UI_WIDTH * HEIGHT; i++) {
        const uint16_t c = s_frame[i];
        const unsigned char rgb[3] = {(c >> 11) * 255 / 31, ((c >> 5) & 63) * 255 / 63,
                                      (c & 31) * 255 / 31};
        fwrite(rgb, 1, 3, file);
    }
    fclose(file);
}

static void load(const char *topic)
{
    static char json[16384];
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.json", s_data_dir, topic);
    FILE *file = fopen(path, "rb");
    CHECK(file != NULL);
    const size_t length = fread(json, 1, sizeof(json) - 1, file);
    fclose(file);
    json[length] = '\0';
    CHECK(sim_ingest(topic, json));
}

static void setup(void)
{
    lv_init();
    static lv_display_t *display;
    display = lv_display_create(UI_WIDTH, HEIGHT);
    lv_display_set_flush_cb(display, flush);
    lv_display_set_buffers(display, s_frame, NULL, sizeof(s_frame), LV_DISPLAY_RENDER_MODE_DIRECT);

    static board_t board;
    board.display = display;
    board.keypad = lv_indev_create();
    lv_indev_set_type(board.keypad, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(board.keypad, keypad_read);
    board.encoder = lv_indev_create();
    lv_indev_set_type(board.encoder, LV_INDEV_TYPE_ENCODER);
    lv_indev_set_read_cb(board.encoder, encoder_read);
    board.touch = lv_indev_create();
    lv_indev_set_type(board.touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(board.touch, touch_read);

    setenv("TZ", SETTINGS_DEFAULT_TZ, 1);
    tzset();
    sim_now = NOW;
    settings_defaults(&sim_settings);
    sim_net = (net_status_t){.wifi = WIFI_STATE_CONNECTED,
                             .ssid = "Shack",
                             .rssi = -58,
                             .mqtt_connected = true,
                             .time_valid = true};
    ui_start(&board, PAGE_WIZARD_CALLSIGN);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <data dir> <output dir>\n", argv[0]);
        return 2;
    }
    s_data_dir = argv[1];
    s_out_dir = argv[2];
    setup();
    sim_net.wifi = WIFI_STATE_SEARCHING;
    shot("00-splash");
    run(2500);  // splash time
    sim_net.wifi = WIFI_STATE_CONNECTED;

    // The wide display is only photographed: the touch positions below fit 320x240.
    if (UI_WIDE) {
        key('x');
        ui_show(PAGE_MAIN);
        strcpy(sim_settings.callsign, "OE0DEMO");
        strcpy(sim_settings.locator, "JN66ur");
        run(600);
        const char *const all[] = {"status", "solar", "pota", "dx", "mesh", "news"};
        for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
            load(all[i]);
        }
        const char *const names[] = {"01-clock", "02-band", "03-pota", "04-dx",
                                     "05-mesh",  "06-news", "07-settings"};
        for (int i = 0; i < TAB_COUNT; i++) {
            ui_show(PAGE_MAIN);
            run(300);
            key('1' + i);
            shot(names[i]);
        }
        key('3');
        ball(0, 1);
        click();
        shot("03-pota-detail");
        ui_show(PAGE_STATION);
        shot("12-station");
        sim_ota = (ota_status_t){.state = OTA_STATE_AVAILABLE, .version = "0.2.0"};
        ui_show(PAGE_MAIN);
        run(600);
        shot("15-update-offered");
        tap(UI_WIDTH / 2 - 55, 10);  // the title in the status bar
        CHECK(ui_page() == PAGE_UPDATE);
        shot("15-update");
        sim_ota = (ota_status_t){
            .state = OTA_STATE_DOWNLOADING, .version = "0.2.0", .percent = 42};
        shot("15-update-loading");
        puts("sim: ok (wide, screenshots only)");
        return 0;
    }

    // First run wizard, keyboard only.
    CHECK(ui_page() == PAGE_WIZARD_CALLSIGN);
    type("oe0demo");
    shot("10-wizard");
    key(LV_KEY_ENTER);
    CHECK(ui_page() == PAGE_WIZARD_LOCATOR);
    type("jn66ur");
    key(LV_KEY_ENTER);
    CHECK(ui_page() == PAGE_WIFI);
    CHECK(strcmp(sim_settings.callsign, "OE0DEMO") == 0);
    CHECK(strcmp(sim_settings.locator, "JN66ur") == 0);
    ball(0, 1);  // "Netzwerk suchen" -> "Weiter"
    click();
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_CLOCK);

    // Pages without data.
    key('3');
    CHECK(ui_tab() == TAB_POTA);
    shot("21-pota-waiting");
    key('1');

    const char *const topics[] = {"status", "solar", "pota", "dx", "mesh", "news"};
    for (size_t i = 0; i < sizeof(topics) / sizeof(topics[0]); i++) {
        load(topics[i]);
    }
    run(1000);
    shot("01-clock");

    // Number keys and "s".
    key('2');
    CHECK(ui_tab() == TAB_BAND);
    shot("02-band");

    // Trackball left and right turn pages.
    ball(1, 0);
    CHECK(ui_tab() == TAB_POTA);
    shot("03-pota");

    // Up and down select, click opens, Backspace closes and keeps the page.
    ball(0, 1);
    ball(0, 1);
    shot("03-pota-selected");
    click();
    CHECK(ui_page() == PAGE_DETAIL);
    shot("03-pota-detail");
    key(LV_KEY_BACKSPACE);
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_POTA);

    ball(1, 0);
    CHECK(ui_tab() == TAB_DX);
    for (int i = 0; i < 12; i++) {
        ball(0, 1);  // scrolls the list
    }
    shot("04-dx");
    key(LV_KEY_ENTER);
    CHECK(ui_page() == PAGE_DETAIL);
    shot("04-dx-detail");
    key(LV_KEY_ESC);
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_DX);

    key('5');
    CHECK(ui_tab() == TAB_MESH);
    shot("05-mesh");
    ball(0, 1);

    key('6');
    CHECK(ui_tab() == TAB_NEWS);
    shot("06-news");
    click();
    CHECK(ui_page() == PAGE_DETAIL);
    shot("06-news-qr");
    click();  // the only button closes
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_NEWS);

    // Settings: reachable by key, operable by trackball, back to the same tab.
    key('s');
    CHECK(ui_tab() == TAB_SETTINGS);
    shot("07-settings");
    ball(0, 1);
    ball(0, 1);  // "Filter"
    click();
    CHECK(ui_page() == PAGE_FILTER);
    shot("07-filter");
    for (int i = 0; i < 5; i++) {
        ball(0, 1);  // checkbox "20m"
    }
    click();
    for (int i = 0; i < SETTINGS_BAND_COUNT - 5 + SETTINGS_MODE_COUNT + 1; i++) {
        ball(0, 1);  // rest of the boxes and the prefix field: now on "Speichern"
    }
    click();
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_SETTINGS);
    CHECK(sim_settings.band_mask == 1u << 5);

    // Number keys also work from the settings buttons, and the filter applies.
    key('4');
    CHECK(ui_tab() == TAB_DX);
    shot("04-dx-filtered");

    // The first and last page are the ends.
    key('1');
    ball(-1, 0);
    CHECK(ui_tab() == TAB_CLOCK);

    // Touch: swipe to the next page and back, tap a row.
    swipe(280, 40);
    CHECK(ui_tab() == TAB_BAND);
    swipe(280, 40);
    CHECK(ui_tab() == TAB_POTA);
    tap(100, 30);
    CHECK(ui_page() == PAGE_DETAIL);
    key(LV_KEY_BACKSPACE);
    swipe(40, 280);
    CHECK(ui_page() == PAGE_MAIN && ui_tab() == TAB_BAND);

    // Swipes also work over the scrollable pages, and taps on buttons and rows.
    key('5');
    run(600);  // let the page animation finish before the finger comes down
    swipe(280, 40);
    CHECK(ui_tab() == TAB_NEWS);
    tap(100, 30);
    CHECK(ui_page() == PAGE_DETAIL);
    key(LV_KEY_BACKSPACE);
    swipe(280, 40);
    CHECK(ui_tab() == TAB_SETTINGS);
    swipe(40, 280);
    CHECK(ui_tab() == TAB_NEWS);
    key('s');
    tap(238, 60);  // "WLAN"
    CHECK(ui_page() == PAGE_WIFI);
    shot("11-wifi");
    ui_show(PAGE_STATION);
    run(400);
    shot("12-station");
    ui_show(PAGE_DISPLAY);
    run(400);
    shot("13-display");
    ui_show(PAGE_HWTEST);
    run(400);
    shot("14-hwtest");

    // Updates: offered in the status bar, "u" opens the page and a second "u" installs.
    sim_ota = (ota_status_t){.state = OTA_STATE_AVAILABLE, .version = "0.2.0"};
    ui_show(PAGE_MAIN);
    run(800);
    shot("15-update-offered");
    key('u');
    CHECK(ui_page() == PAGE_UPDATE && sim_ota_installs == 0);
    shot("15-update");
    key('u');
    CHECK(sim_ota_installs == 1);
    sim_ota = (ota_status_t){.state = OTA_STATE_DOWNLOADING, .version = "0.2.0", .percent = 42};
    shot("15-update-loading");
    sim_ota = (ota_status_t){.state = OTA_STATE_UP_TO_DATE};
    ui_show(PAGE_MAIN);
    run(400);
    key('4');
    tap(100, 30);
    CHECK(ui_page() == PAGE_DETAIL);
    key(LV_KEY_BACKSPACE);

    // The news selection survives the detail page.
    key('6');
    ball(0, 1);
    click();
    CHECK(ui_page() == PAGE_DETAIL);
    key(LV_KEY_BACKSPACE);
    shot("06-news-selected");
    key('2');

    // Stale data, server offline and no connection.
    sim_now += 4 * 3600;
    sim_net.mqtt_connected = false;
    sim_net.mqtt_retry_in_s = 12;
    run(1200);
    shot("08-stale");
    sim_net.mqtt_connected = true;
    CHECK(sim_ingest("status", "{\"v\":1,\"ts\":1795874700,\"offline\":true}"));
    shot("08-offline");

    // Updates while a list is open and while pages change must not crash.
    for (int round = 0; round < 20; round++) {
        key('1' + round % 7);
        load(topics[round % 6]);
        CHECK(sim_ingest("dx", "{\"v\":1,\"ts\":1,\"spots\":[]}"));
        run(600);
        load("dx");
        ball(0, round % 2 ? 1 : -1);
        click();
        if (ui_page() == PAGE_DETAIL) {
            key(LV_KEY_BACKSPACE);
        } else if (ui_page() != PAGE_MAIN) {
            ui_show(PAGE_MAIN);
            run(200);
        }
    }
    puts("sim: ok");
    return 0;
}
