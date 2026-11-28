// The pages of the main view. Only one instance of each exists at a time.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "model.h"
#include "settings.h"

typedef struct {
    const char *name;
    topic_t topic;  // TOPIC_COUNT for tabs without data
    int interval_s;  // publish interval of the topic, for the stale hint
    // Builds the widgets into the tile body.
    void (*create)(lv_obj_t *body);
    // "data" is true after a new message, else only the minute or the clock moved on.
    void (*refresh)(bool data);
    void (*move)(int delta);  // trackball up/down, may be NULL
    void (*activate)(void);   // click or Enter, may be NULL
} tab_t;

extern const tab_t tab_clock, tab_band, tab_pota, tab_dx, tab_mesh, tab_news, tab_settings;

// Settings as they were when the main view was built.
const settings_t *tabs_settings(void);
// Current time, 0 while the clock is not set.
int64_t tabs_now(void);
// Working copy of a topic for the tab being built. Kept for the lifetime of the program; with
// little memory all tabs get the same one.
void *tabs_buffer(size_t size);
// Registers a widget of the settings tab for the focus group and the shortcut keys.
void tabs_add_focus(lv_obj_t *obj);
