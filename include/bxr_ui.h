/**
 * File `bxr_ui.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 *
 * # UI
 *
 * Immediate mode UI, derived from microui by rxi.
 *
 * Every frame, the UI is described between `bxr_ui_begin()` and `bxr_ui_end()`.
 * Calls in between only record draw commands; `bxr_ui_end()` replays them
 * through the painter, so it must be called inside a painter pass (see
 * `bxr_painter_begin()`). Rects are in the coordinate space of that pass.
 *
 * Windows are identified by their title and keep their state between frames.
 * Text uses the engine's default font (`bxr_font_default_get()`)
 * unless another one is set with `bxr_ui_set_font()`.
 *
 * Typical usage:
 *
 * ```cpp
 * bxr_ui_t *ui = bxr_ui_create();
 * bxr_ui_set_font(ui, font); // optional
 *
 * // Every frame, inside a painter pass:
 * bxr_ui_begin(ui);
 *
 * if (bxr_ui_begin_window(ui, "Settings", rect, 0) == 0) {
 *   bxr_rect_t item = bxr_ui_layout_next(ui);
 *   // ...
 *   bxr_ui_end_window(ui);
 * }
 *
 * bxr_ui_end(ui);
 *
 * // On shutdown:
 * bxr_ui_destroy(ui);
 * ```
 */

#ifndef BXR_UI_H_
#define BXR_UI_H_

#include <SDL3/SDL.h>

#include "bxr_color.h"
#include "bxr_defs.h"
#include "bxr_font.h"
#include "bxr_math.h"

/**
 * ## Typedefs
 */

/**
 * Identifier of a UI element, a hash of user data chained with the IDs pushed
 * with `bxr_ui_push_id()`. See `bxr_ui_get_id()`.
 */
typedef Uint32 bxr_ui_id_t;

/**
 * Handle to a UI context.
 */
typedef struct bxr_ui_s bxr_ui_t;

/**
 * ## Enums
 */

/**
 * Options of a UI element, combined with `|`.
 *
 * - `BXR_UI_OPT_ALIGN_CENTER` center the content horizontally.
 * - `BXR_UI_OPT_ALIGN_RIGHT` align the content to the right.
 * - `BXR_UI_OPT_NO_TITLE` do not draw the window title bar.
 * - `BXR_UI_OPT_NO_BACKGROUND` do not draw the window background.
 * - `BXR_UI_OPT_NO_BORDER` do not draw the window border; the body then takes
 *   the whole window rect.
 * - `BXR_UI_OPT_AUTO_SIZE` resize the window to fit its content.
 */
typedef enum
{
  BXR_UI_OPT_ALIGN_CENTER  = (1 << 0),
  BXR_UI_OPT_ALIGN_RIGHT   = (1 << 1),
  BXR_UI_OPT_NO_TITLE      = (1 << 3),
  BXR_UI_OPT_NO_BACKGROUND = (1 << 4),
  BXR_UI_OPT_NO_BORDER     = (1 << 5),
  BXR_UI_OPT_AUTO_SIZE     = (1 << 6),
} bxr_ui_opt_e;

/**
 * Color slots of the UI style, changed with `bxr_ui_style_push()`.
 *
 * - `BXR_UI_STYLE_WINDOW_BACKGROUND` window background, default
 *   `BXR_COLOR_GRAY_700`.
 * - `BXR_UI_STYLE_WINDOW_BORDER` window border, default `BXR_COLOR_GRAY_900`.
 * - `BXR_UI_STYLE_WINDOW_TITLE` window title text, default `BXR_COLOR_WHITE`.
 * - `BXR_UI_STYLE_WINDOW_TITLE_BACKGROUND` window title bar, default
 *   `BXR_COLOR_GRAY_900`.
 * - `BXR_UI_STYLE_TEXT` text, default `BXR_COLOR_WHITE`.
 * - `BXR_UI_STYLE_TEXT_DISABLED` disabled text, default `BXR_COLOR_GRAY_500`.
 * - `BXR_UI_STYLE_MAX` number of slots, not a valid slot.
 */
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

/**
 * ## API
 */

/**
 * Create a UI context with the default style and the engine's default font
 * (see `bxr_font_default_get()`).
 *
 * Must be called after the engine is initialized (e.g. in the game setup).
 *
 * `return` the new UI context, or NULL if allocation failed. Call
 * `bxr_get_error()` for more information.
 *
 * **Note**: the caller must free the result with `bxr_ui_destroy()`.
 */
BXR_API bxr_ui_t *bxr_ui_create(void);

/**
 * Destroy a UI context and free its memory.
 *
 * No font is destroyed.
 *
 * `ui` the UI context to destroy. NULL is ignored.
 */
BXR_API void bxr_ui_destroy(bxr_ui_t *ui);

/**
 * Begin a UI frame.
 *
 * Resets the style and the recorded commands. Must be paired with
 * `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 */
BXR_API void bxr_ui_begin(bxr_ui_t *ui);

/**
 * End a UI frame and draw it.
 *
 * Replays the commands recorded since `bxr_ui_begin()` through the painter,
 * then resets the painter state. Every `bxr_ui_push_id()` and
 * `bxr_ui_style_push()` must have been popped.
 *
 * `ui` the UI context. Must not be NULL.
 */
BXR_API void bxr_ui_end(bxr_ui_t *ui);

/**
 * Override a style color until it is popped with `bxr_ui_style_pop()`.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `style` the color slot to change, in `[0, BXR_UI_STYLE_MAX)`.
 *
 * `color` the new color.
 */
BXR_API void
bxr_ui_style_push(bxr_ui_t *ui, bxr_ui_style_e style, bxr_color_t color);

/**
 * Restore the colors overridden by the last `count` calls to
 * `bxr_ui_style_push()`.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `count` the number of overrides to pop. Must not exceed the number pushed.
 */
BXR_API void bxr_ui_style_pop(bxr_ui_t *ui, int count);

/**
 * Compute the ID of some data, chained with the last ID pushed with
 * `bxr_ui_push_id()`.
 *
 * The same data gives a different ID under a different pushed ID, so elements
 * with the same label can be told apart.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `data` the bytes to hash, e.g. a label or a pointer.
 *
 * `size` the number of bytes in `data`.
 *
 * `return` the ID.
 */
BXR_API bxr_ui_id_t bxr_ui_get_id(bxr_ui_t *ui, const void *data, int size);

/**
 * Push the ID of some data on the ID stack, see `bxr_ui_get_id()`.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`, and paired with
 * `bxr_ui_pop_id()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `data` the bytes to hash.
 *
 * `size` the number of bytes in `data`.
 */
BXR_API void bxr_ui_push_id(bxr_ui_t *ui, const void *data, int size);

/**
 * Pop the last ID pushed with `bxr_ui_push_id()`.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 */
BXR_API void bxr_ui_pop_id(bxr_ui_t *ui);

/**
 * Set the font used to draw text, replacing the default font.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `font` the font. Must not be NULL. Borrowed, must outlive the UI context.
 */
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

/**
 * Set the rect of the next layout item.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `rect` the rect of the next item.
 *
 * `relative` nonzero if `rect` is relative to the layout body, zero if it is
 * absolute.
 */
BXR_API void
bxr_ui_layout_set_next(bxr_ui_t *ui, bxr_rect_t rect, int relative);

/**
 * Get the next layout rect for the current layout.
 *
 * The returned rect is in character units, not pixels.
 */
BXR_API bxr_rect_t bxr_ui_layout_next(bxr_ui_t *ui);

/**
 * Begin a window.
 *
 * Draws the background, border and title bar unless disabled by `opts`, and
 * starts a single-column layout in the window body. Must be called between
 * `bxr_ui_begin()` and `bxr_ui_end()`, and paired with `bxr_ui_end_window()`
 * when it succeeds.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `title` the NUL-terminated window title. Must not be NULL. Also identifies
 * the window, see `bxr_ui_get_id()`.
 *
 * `rect` the window rect.
 *
 * `opts` a combination of `bxr_ui_opt_e` flags, or 0.
 *
 * `return` 0 on success, -1 if no window could be allocated.
 */
BXR_API int bxr_ui_begin_window(bxr_ui_t *ui,
                                const char *title,
                                bxr_rect_t rect,
                                bxr_ui_opt_e opts);

/**
 * End the window begun with `bxr_ui_begin_window()`.
 *
 * Must be called between `bxr_ui_begin()` and `bxr_ui_end()`.
 *
 * `ui` the UI context. Must not be NULL.
 *
 * `return` true.
 */
bool bxr_ui_end_window(bxr_ui_t *ui);

#endif // BXR_UI_H_
