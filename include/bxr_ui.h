/**
 * File `bxr_ui.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 */

#ifndef BXR_UI_H_
#define BXR_UI_H_

#include <SDL3/SDL.h>

#include "bxr_color.h"
#include "bxr_defs.h"
#include "bxr_font.h"
#include "bxr_math.h"

typedef Uint32 bxr_ui_id_t;

typedef struct bxr_ui_s bxr_ui_t;

typedef enum
{
  BXR_UI_OPT_ALIGN_CENTER  = (1 << 0),
  BXR_UI_OPT_ALIGN_RIGHT   = (1 << 1),
  BXR_UI_OPT_NO_TITLE      = (1 << 3),
  BXR_UI_OPT_NO_BACKGROUND = (1 << 4),
  BXR_UI_OPT_NO_BORDER     = (1 << 5),
  BXR_UI_OPT_AUTO_SIZE     = (1 << 6),
} bxr_ui_opt_e;

typedef enum
{
  BXR_UI_STYLE_WINDOW_BACKGROUND,
  BXR_UI_STYLE_WINDOW_BORDER,
  BXR_UI_STYLE_WINDOW_TITLE,
  BXR_UI_STYLE_WINDOW_TITLE_BACKGROUND,
  BXR_UI_STYLE_TEXT,
  BXR_UI_STYLE_TEXT_DISABLED,
  BXR_UI_STYLE_MAX
} bxr_ui_style_e;

BXR_API bxr_ui_t *bxr_ui_create(void);

BXR_API void bxr_ui_destroy(bxr_ui_t *ui);

BXR_API void bxr_ui_begin(bxr_ui_t *ui);

BXR_API void bxr_ui_end(bxr_ui_t *ui);

BXR_API void
bxr_ui_style_push(bxr_ui_t *ui, bxr_ui_style_e style, bxr_color_t color);

BXR_API void bxr_ui_style_pop(bxr_ui_t *ui, int count);

BXR_API bxr_ui_id_t bxr_ui_get_id(bxr_ui_t *ui, const void *data, int size);

BXR_API void bxr_ui_push_id(bxr_ui_t *ui, const void *data, int size);

BXR_API void bxr_ui_pop_id(bxr_ui_t *ui);

BXR_API void bxr_ui_set_font(bxr_ui_t *ui, bxr_font_t *font);

/**
 * Begin a new column in the current layout.
 */
BXR_API void bxr_ui_layout_begin_column(bxr_ui_t *ui);

/**
 * End the current column in the layout.
 */
BXR_API void bxr_ui_layout_end_column(bxr_ui_t *ui);

/**
 * Define a row in the current layout.
 *
 * `items_in_row` is the number of items in the row. Must be less than or equal
 * to `BXR_UI_MAX_LAYOUT_COL`.
 *
 * `item_widths` is an array of widths for each item in the row. The width of
 * each item is in character units. If the width of an item is 0, it will
 * automatically take up the remaining space in the row.
 *
 * `height` is the height of the row in character units. If the height is 0,
 * it will automatically take up the remaining space in the layout.
 */
BXR_API void bxr_ui_layout_row(bxr_ui_t *ui,
                               int items_in_row,
                               const int *item_widths,
                               int height);

/**
 * Set the width of the current layout item.
 *
 * `width` is the width of the item in character units.
 */
BXR_API void bxr_ui_layout_width(bxr_ui_t *ui, int width);

/**
 * Set the height of the current layout row.
 *
 * `height` is the height of the row in character units.
 */
BXR_API void bxr_ui_layout_height(bxr_ui_t *ui, int height);

BXR_API void
bxr_ui_layout_set_next(bxr_ui_t *ui, bxr_rect_t rect, int relative);

/**
 * Get the next layout rect for the current layout.
 *
 * The returned rect is in character units, not pixels.
 */
BXR_API bxr_rect_t bxr_ui_layout_next(bxr_ui_t *ui);

BXR_API int bxr_ui_begin_window(bxr_ui_t *ui,
                                const char *title,
                                bxr_rect_t rect,
                                bxr_ui_opt_e opts);

bool bxr_ui_end_window(bxr_ui_t *ui);

#endif // BXR_UI_H_
