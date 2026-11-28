// Scrollable table with one selected and optionally highlighted rows.
#pragma once

#include <stdbool.h>

#include "lvgl.h"

#define LIST_MAX_ROWS 40

typedef struct {
    lv_obj_t *table;
    int rows, selected;
    bool highlight[LIST_MAX_ROWS];
    void (*activate)(int row);  // touch on a row
} list_t;

void list_create(list_t *list, lv_obj_t *parent, const int *widths, int columns,
                 void (*activate)(int row));
void list_set_rows(list_t *list, int rows);
void list_set_cell(list_t *list, int row, int column, const char *text);
void list_select(list_t *list, int row);  // clamps and scrolls the row into view
void list_move(list_t *list, int delta);
