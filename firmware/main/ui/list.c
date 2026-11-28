#include "list.h"

#include "theme.h"

static void draw(lv_event_t *event)
{
    list_t *list = lv_event_get_user_data(event);
    lv_draw_task_t *task = lv_event_get_draw_task(event);
    lv_draw_dsc_base_t *base = lv_draw_task_get_draw_dsc(task);
    if (base->part != LV_PART_ITEMS || base->id1 >= LIST_MAX_ROWS) {
        return;
    }
    const int row = (int)base->id1;
    lv_draw_fill_dsc_t *fill = lv_draw_task_get_fill_dsc(task);
    if (fill) {
        fill->color = row == list->selected ? UI_COLOR_SURFACE_HI
                      : row % 2             ? UI_COLOR_SURFACE
                                            : UI_COLOR_BG;
        fill->opa = LV_OPA_COVER;
    }
    lv_draw_label_dsc_t *label = lv_draw_task_get_label_dsc(task);
    if (label) {
        label->color = list->highlight[row]    ? UI_COLOR_FAIR
                       : row == list->selected ? UI_COLOR_ACCENT
                                               : UI_COLOR_TEXT;
    }
}

// The table forgets the cell before LV_EVENT_CLICKED, but reports it with this event.
// It is not sent when the finger scrolled or swiped.
static void tapped(lv_event_t *event)
{
    list_t *list = lv_event_get_user_data(event);
    uint32_t row = 0, column = 0;
    lv_table_get_selected_cell(list->table, &row, &column);
    if (row < (uint32_t)list->rows && list->activate) {
        list_select(list, (int)row);
        list->activate((int)row);
    }
}

void list_create(list_t *list, lv_obj_t *parent, const int *widths, int columns,
                 void (*activate)(int row))
{
    *list = (list_t){.activate = activate};
    list->table = lv_table_create(parent);
    lv_group_remove_obj(list->table);  // keys are handled by the page
    lv_obj_remove_style_all(list->table);
    lv_obj_set_size(list->table, LV_PCT(100), LV_PCT(100));
    lv_obj_set_scroll_dir(list->table, LV_DIR_VER);  // horizontal swipes change the page
    lv_obj_set_style_text_font(list->table, UI_FONT_ROW, LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(list->table, UI_WIDE ? 6 : 4, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(list->table, 3, LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(list->table, LV_OPA_COVER, LV_PART_ITEMS);
    lv_table_set_column_count(list->table, columns);
    for (int i = 0; i < columns; i++) {
        lv_table_set_column_width(list->table, i, widths[i]);
    }
    lv_table_set_row_count(list->table, 0);
    lv_obj_add_flag(list->table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
    lv_obj_add_event_cb(list->table, draw, LV_EVENT_DRAW_TASK_ADDED, list);
    lv_obj_add_event_cb(list->table, tapped, LV_EVENT_VALUE_CHANGED, list);
}

void list_set_rows(list_t *list, int rows)
{
    list->rows = rows > LIST_MAX_ROWS ? LIST_MAX_ROWS : rows;
    lv_table_set_row_count(list->table, list->rows);
    if (list->selected >= list->rows) {
        list->selected = list->rows ? list->rows - 1 : 0;
    }
}

void list_set_cell(list_t *list, int row, int column, const char *text)
{
    lv_table_set_cell_ctrl(list->table, row, column, LV_TABLE_CELL_CTRL_TEXT_CROP);
    lv_table_set_cell_value(list->table, row, column, text);
}

void list_select(list_t *list, int row)
{
    if (!list->rows) {
        return;
    }
    list->selected = row < 0 ? 0 : row >= list->rows ? list->rows - 1 : row;
    lv_obj_update_layout(list->table);
    // All rows are one line, so they have the same height.
    // Round: the table reports its height without the last border.
    const int32_t height = (lv_obj_get_self_height(list->table) + list->rows / 2) / list->rows;
    const int32_t top = height * list->selected;
    const int32_t view = lv_obj_get_height(list->table);
    const int32_t scroll = lv_obj_get_scroll_y(list->table);
    if (top < scroll) {
        lv_obj_scroll_to_y(list->table, top, LV_ANIM_OFF);
    } else if (top + height > scroll + view) {
        lv_obj_scroll_to_y(list->table, top + height - view, LV_ANIM_OFF);
    }
    lv_obj_invalidate(list->table);
}

void list_move(list_t *list, int delta)
{
    list_select(list, list->selected + delta);
}
