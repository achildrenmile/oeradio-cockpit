// UTC and local time, sunrise and sunset, and the greyline map.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "assets/worldmap.h"
#include "calc.h"
#include "strings_de.h"
#include "tabs.h"
#include "theme.h"
#include "ui.h"

#define TWILIGHT_COS (-0.1045f)  // civil twilight, sun 6 degrees below the horizon

static lv_obj_t *s_utc, *s_local, *s_sun, *s_map;
static uint16_t *s_pixels;  // allocated once, kept across page changes
static int64_t s_map_minute;
static double s_lat, s_lon;
static bool s_located;

// Day, twilight and night.
static uint16_t shade(bool land, int light)
{
    lv_color_t color = land ? UI_COLOR_LAND : UI_COLOR_SEA;
    if (light < 2) {
        color = lv_color_mix(color, lv_color_black(), light ? LV_OPA_60 : LV_OPA_30);
    }
    return lv_color_to_u16(color);
}

// Redrawn once a minute, not per frame. The inner loop uses the single precision FPU.
static void draw_map(time_t now, bool night_known)
{
    double sun_lat = 0, sun_lon = 0;
    if (night_known) {
        calc_subsolar(now, &sun_lat, &sun_lon);
    }
    uint16_t shades[2][3];
    for (int light = 0; light < 3; light++) {
        shades[0][light] = shade(false, light);
        shades[1][light] = shade(true, light);
    }
    const float rad = 3.14159265f / 180;
    static float cos_dlon[WORLDMAP_WIDTH];
    for (int x = 0; x < WORLDMAP_WIDTH; x++) {
        const float lon = -180 + (x + 0.5f) * 360 / WORLDMAP_WIDTH;
        cos_dlon[x] = cosf((lon - (float)sun_lon) * rad);
    }
    for (int y = 0; y < WORLDMAP_HEIGHT; y++) {
        const float lat = 90 - (y + 0.5f) * 180 / WORLDMAP_HEIGHT;
        const float a = sinf(lat * rad) * sinf((float)sun_lat * rad);
        const float b = cosf(lat * rad) * cosf((float)sun_lat * rad);
        for (int x = 0; x < WORLDMAP_WIDTH; x++) {
            const bool land = worldmap_land[y * WORLDMAP_STRIDE + x / 8] & (0x80 >> (x % 8));
            const float height = night_known ? a + b * cos_dlon[x] : 1;
            const int light = height >= 0 ? 2 : height >= TWILIGHT_COS ? 1 : 0;
            s_pixels[y * WORLDMAP_WIDTH + x] = shades[land][light];
        }
    }
    if (s_located) {
        const int px = (int)((s_lon + 180) * WORLDMAP_WIDTH / 360);
        const int py = (int)((90 - s_lat) * WORLDMAP_HEIGHT / 180);
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                const int x = px + dx, y = py + dy;
                if (x >= 0 && x < WORLDMAP_WIDTH && y >= 0 && y < WORLDMAP_HEIGHT) {
                    s_pixels[y * WORLDMAP_WIDTH + x] = lv_color_to_u16(
                        abs(dx) == 2 || abs(dy) == 2 ? lv_color_white() : UI_COLOR_POOR);
                }
            }
        }
    }
    lv_obj_invalidate(s_map);
}

static void show_sun(const struct tm *utc)
{
    const char *locator = tabs_settings()->locator;
    if (!s_located) {
        lv_label_set_text(s_sun, locator);
        return;
    }
    const sun_times_t sun = calc_sun_times(utc->tm_yday + 1, s_lat, s_lon);
    if (sun.kind == SUN_ALWAYS_UP) {
        lv_label_set_text_fmt(s_sun, STR_CLOCK_POLAR_DAY_FMT, locator);
    } else if (sun.kind == SUN_ALWAYS_DOWN) {
        lv_label_set_text_fmt(s_sun, STR_CLOCK_POLAR_NIGHT_FMT, locator);
    } else {
        lv_label_set_text_fmt(s_sun, STR_CLOCK_SUN_FMT, locator, sun.rise_min / 60,
                              sun.rise_min % 60, sun.set_min / 60, sun.set_min % 60);
    }
}

static void refresh(bool data)
{
    static const char *const weekdays[] = STR_CLOCK_WEEKDAYS;
    const time_t now = (time_t)tabs_now();
    if (!now) {
        lv_label_set_text(s_utc, STR_BAR_NO_TIME);
        lv_label_set_text(s_local, STR_CLOCK_WAITING);
        lv_label_set_text(s_sun, tabs_settings()->locator);
        return;
    }
    struct tm utc, local;
    gmtime_r(&now, &utc);
    localtime_r(&now, &local);
    lv_label_set_text_fmt(s_utc, STR_CLOCK_UTC_FMT, utc.tm_hour, utc.tm_min, utc.tm_sec);
    lv_label_set_text_fmt(s_local, STR_CLOCK_LOCAL_FMT, local.tm_hour, local.tm_min,
                          weekdays[local.tm_wday % 7], local.tm_mday, local.tm_mon + 1,
                          local.tm_year + 1900);
    if (now / 60 != s_map_minute) {
        s_map_minute = now / 60;
        show_sun(&utc);
        if (s_pixels) {
            draw_map(now, true);
        }
    }
}

static lv_obj_t *centered(lv_obj_t *parent, const lv_font_t *font, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, "");
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}

static void create(lv_obj_t *body)
{
    s_utc = centered(body, UI_FONT_HUGE, 0);
    lv_obj_t *unit = lv_label_create(body);
    lv_label_set_text(unit, STR_CLOCK_UTC);
    lv_obj_set_style_text_font(unit, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(unit, UI_COLOR_ACCENT, 0);
    lv_obj_align(unit, LV_ALIGN_TOP_RIGHT, -16, 30);
    s_local = centered(body, UI_FONT_SMALL, 52);
    lv_obj_set_style_text_color(s_local, UI_COLOR_MUTED, 0);
    s_sun = centered(body, UI_FONT_SMALL, 68);

    s_located = calc_locator(tabs_settings()->locator, &s_lat, &s_lon);
    s_map_minute = -1;
    if (!s_pixels) {
        s_pixels = lv_malloc(WORLDMAP_WIDTH * WORLDMAP_HEIGHT * sizeof(*s_pixels));
    }
    if (s_pixels) {
        s_map = lv_canvas_create(body);
        lv_canvas_set_buffer(s_map, s_pixels, WORLDMAP_WIDTH, WORLDMAP_HEIGHT,
                             LV_COLOR_FORMAT_RGB565);
        lv_obj_align(s_map, LV_ALIGN_BOTTOM_MID, 0, -1);
        draw_map(0, false);
    }
}

const tab_t tab_clock = {
    .name = STR_PAGE_CLOCK,
    .topic = TOPIC_COUNT,
    .create = create,
    .refresh = refresh,
};
