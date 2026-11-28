// Greyline map of the wide display. It needs no frame buffer: the land mask is drawn from
// flash and the night is shaded with translucent rectangles.
#pragma once

#include <stdbool.h>
#include <time.h>

#include "lvgl.h"

lv_obj_t *worldview_create(lv_obj_t *parent);
// "now" 0 draws the map without day and night. "lat"/"lon" mark the station if "located".
void worldview_update(lv_obj_t *map, time_t now, bool located, double lat, double lon);
