// MeshCore: how many are on air, recent public messages, busiest repeaters.
#include <stdio.h>
#include <time.h>

#include "calc.h"
#include "store.h"
#include "strings_de.h"
#include "tabs.h"
#include "theme.h"
#include "ui.h"

static mesh_msg_t *s_data;
static lv_obj_t *s_body, *s_nodes, *s_repeaters, *s_text;
static char *s_buffer;
#define BUFFER_SIZE 4096

static void append(size_t *used, const char *format, const char *a, const char *b, const char *c)
{
    if (*used < BUFFER_SIZE) {
        *used += (size_t)snprintf(s_buffer + *used, BUFFER_SIZE - *used, format, a, b, c);
    }
}

static void refresh(bool data)
{
    if (!s_data || !s_buffer || !store_get(TOPIC_MESH, s_data)) {
        return;
    }
    lv_label_set_text_fmt(s_nodes, "%d", s_data->nodes_online);
    lv_label_set_text_fmt(s_repeaters, "%d", s_data->repeaters_online);

    const int64_t now = tabs_now() ? tabs_now() : s_data->head.ts;
    size_t used = 0;
    append(&used, "%s\n%s%s", STR_MESH_MESSAGES, "", "");
    for (size_t i = 0; i < s_data->recent_count; i++) {
        const mesh_message_t *message = &s_data->recent[i];
        char from[96], channel[64], text[400], age[8], head[200];
        calc_displayable(from, sizeof(from), message->from);
        calc_displayable(channel, sizeof(channel), message->channel);
        calc_displayable(text, sizeof(text), message->text);
        calc_age(age, sizeof(age), now, message->t);
        snprintf(head, sizeof(head), "%s (%s, %s)", from, channel, age);
        append(&used, "%s: %s%s\n", head, text, "");
    }
    if (!s_data->recent_count) {
        append(&used, "%s\n%s%s", STR_NO_ENTRIES, "", "");
    }
    append(&used, "\n%s\n%s%s", STR_MESH_TOP, "", "");
    for (size_t i = 0; i < s_data->repeater_count; i++) {
        char name[128], age[8];
        calc_displayable(name, sizeof(name), s_data->repeaters[i].name);
        calc_age(age, sizeof(age), now, s_data->repeaters[i].seen);
        append(&used, "%s (%s)\n%s", name, age, "");
    }
    // Message texts come from strangers: recolor markup stays off for this label.
    lv_label_set_text(s_text, s_buffer);
}

static void move(int delta)
{
    const int32_t room =
        delta > 0 ? lv_obj_get_scroll_bottom(s_body) : lv_obj_get_scroll_top(s_body);
    const int32_t step = room < 40 ? room : 40;
    if (step > 0) {
        lv_obj_scroll_by(s_body, 0, delta > 0 ? -step : step, LV_ANIM_OFF);
    }
}

static lv_obj_t *counter(lv_obj_t *parent, const char *caption)
{
    lv_obj_t *box = ui_card(parent, 0, 0, (UI_WIDTH - 32) / 2, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(box, 10, 0);
    lv_obj_set_style_pad_ver(box, 4, 0);
    lv_obj_t *value = ui_label(box, STR_NONE);
    lv_obj_set_style_text_font(value, UI_FONT_LARGE, 0);
    lv_obj_set_style_text_color(value, UI_COLOR_ACCENT, 0);
    lv_obj_t *label = ui_label(box, caption);
    lv_obj_set_style_text_font(label, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_MUTED, 0);
    return value;
}

static void create(lv_obj_t *body)
{
    if (!s_data) {
        s_data = tabs_buffer(sizeof(*s_data));
        s_buffer = lv_malloc(BUFFER_SIZE);
    }
    s_body = body;
    lv_obj_add_flag(body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(body, 8, 0);
    lv_obj_set_style_pad_row(body, 8, 0);

    lv_obj_t *row = ui_row(body);
    s_nodes = counter(row, STR_MESH_NODES);
    s_repeaters = counter(row, STR_MESH_REPEATERS);
    s_text = ui_label(body, STR_WAITING);
    lv_obj_set_style_text_font(s_text, UI_FONT_ROW, 0);
}

const tab_t tab_mesh = {
    .name = STR_PAGE_MESH,
    .topic = TOPIC_MESH,
    .interval_s = 30,
    .create = create,
    .refresh = refresh,
    .move = move,
};
