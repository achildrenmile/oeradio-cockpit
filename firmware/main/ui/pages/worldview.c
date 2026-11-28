#include "worldview.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "calc.h"
#include "theme.h"
#include "ui.h"

#if UI_WIDE

#include "assets/worldmap_wide.h"

#define MAP_WIDTH 480
#define MAP_HEIGHT 240
#define COLUMN 3  // width of one shading strip
#define COLUMNS (MAP_WIDTH / COLUMN)
#define LEVELS 2  // twilight, night
#define RUNS 2    // a column can be dark at both poles

static const float s_threshold[LEVELS] = {0, -0.1045f};  // horizon, civil twilight

// Rows [from, to) of each column that are darker than a threshold.
static uint8_t s_from[LEVELS][COLUMNS][RUNS], s_to[LEVELS][COLUMNS][RUNS];
static int16_t s_sun_x, s_sun_y, s_home_x, s_home_y;
static bool s_night_known, s_located;

static void shade_columns(time_t now)
{
    double sun_lat = 0, sun_lon = 0;
    calc_subsolar(now, &sun_lat, &sun_lon);
    s_sun_x = (int16_t)((sun_lon + 180) * MAP_WIDTH / 360);
    s_sun_y = (int16_t)((90 - sun_lat) * MAP_HEIGHT / 180);

    const float rad = 3.14159265f / 180;
    memset(s_from, 0, sizeof(s_from));
    memset(s_to, 0, sizeof(s_to));
    for (int column = 0; column < COLUMNS; column++) {
        const float lon = -180 + (column + 0.5f) * 360 / COLUMNS;
        const float cos_dlon = cosf((lon - (float)sun_lon) * rad);
        int runs[LEVELS] = {0};
        bool dark[LEVELS] = {false};
        for (int y = 0; y <= MAP_HEIGHT; y++) {
            const float lat = 90 - (y + 0.5f) * 180 / MAP_HEIGHT;
            const float height = sinf(lat * rad) * sinf((float)sun_lat * rad) +
                                 cosf(lat * rad) * cosf((float)sun_lat * rad) * cos_dlon;
            for (int level = 0; level < LEVELS; level++) {
                const bool now_dark = y < MAP_HEIGHT && height < s_threshold[level];
                if (now_dark != dark[level] && runs[level] < RUNS) {
                    if (now_dark) {
                        s_from[level][column][runs[level]] = (uint8_t)y;
                    } else {
                        s_to[level][column][runs[level]++] = (uint8_t)y;
                    }
                }
                dark[level] = now_dark;
            }
        }
    }
}

static void rectangle(lv_layer_t *layer, int x, int y, int width, int height, lv_color_t color,
                      lv_opa_t opa, int radius)
{
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;
    dsc.bg_opa = opa;
    dsc.radius = radius;
    const lv_area_t area = {x, y, x + width - 1, y + height - 1};
    lv_draw_rect(layer, &dsc, &area);
}

static void draw(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t map;
    lv_obj_get_coords(lv_event_get_target_obj(event), &map);

    rectangle(layer, map.x1, map.y1, MAP_WIDTH, MAP_HEIGHT, UI_COLOR_SEA, LV_OPA_COVER, 0);
    lv_draw_image_dsc_t land;
    lv_draw_image_dsc_init(&land);
    land.src = &worldmap_wide;
    land.recolor = UI_COLOR_LAND;
    land.recolor_opa = LV_OPA_COVER;
    lv_draw_image(layer, &land, &map);

    const lv_area_t *clip = &layer->_clip_area;
    for (int column = 0; s_night_known && column < COLUMNS; column++) {
        const int x = map.x1 + column * COLUMN;
        if (x + COLUMN <= clip->x1 || x > clip->x2) {
            continue;
        }
        for (int level = 0; level < LEVELS; level++) {
            for (int run = 0; run < RUNS; run++) {
                const int from = s_from[level][column][run], to = s_to[level][column][run];
                // Skip strips outside the part that is being redrawn.
                if (to > from && map.y1 + to > clip->y1 && map.y1 + from <= clip->y2) {
                    rectangle(layer, x, map.y1 + from, COLUMN, to - from, lv_color_black(),
                              LV_OPA_40, 0);
                }
            }
        }
    }
    if (s_night_known) {
        rectangle(layer, map.x1 + s_sun_x - 5, map.y1 + s_sun_y - 5, 11, 11, UI_COLOR_SUN,
                  LV_OPA_COVER, LV_RADIUS_CIRCLE);
    }
    if (s_located) {
        rectangle(layer, map.x1 + s_home_x - 4, map.y1 + s_home_y - 4, 9, 9, lv_color_white(),
                  LV_OPA_COVER, LV_RADIUS_CIRCLE);
        rectangle(layer, map.x1 + s_home_x - 2, map.y1 + s_home_y - 2, 5, 5, UI_COLOR_POOR,
                  LV_OPA_COVER, LV_RADIUS_CIRCLE);
    }
}

lv_obj_t *worldview_create(lv_obj_t *parent)
{
    lv_obj_t *map = lv_obj_create(parent);
    lv_obj_remove_style_all(map);
    lv_obj_set_size(map, MAP_WIDTH, MAP_HEIGHT);
    lv_obj_remove_flag(map, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(map, LV_OBJ_FLAG_CLICKABLE);  // swipes go to the page
    lv_obj_add_event_cb(map, draw, LV_EVENT_DRAW_MAIN, NULL);
    return map;
}

void worldview_update(lv_obj_t *map, time_t now, bool located, double lat, double lon)
{
    s_night_known = now != 0;
    if (s_night_known) {
        shade_columns(now);
    }
    s_located = located;
    s_home_x = (int16_t)((lon + 180) * MAP_WIDTH / 360);
    s_home_y = (int16_t)((90 - lat) * MAP_HEIGHT / 180);
    lv_obj_invalidate(map);
}

#else

lv_obj_t *worldview_create(lv_obj_t *parent)
{
    return NULL;
}

void worldview_update(lv_obj_t *map, time_t now, bool located, double lat, double lon)
{
}

#endif
