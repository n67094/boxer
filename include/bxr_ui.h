/**
 * File `bxr_ui.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 *
 * This is an altered and extended version of microui by rxi (Thanks for the
 * inspiration; I like your minimalist style).
 *
 * https://github.com/rxi/microui
 *
 * For people familiar with microui, here's a non-exhaustive list of the main
 * differences:
 *
 * - Gamepad support
 * - Variable font size support
 * - Image support
 * - Dynamic string size
 * - Cleaner code
 * - Various fixes and improvements
 *
 * Copyright (c) 2024 rxi
 */

#ifndef BXR_UI_H_
#define BXR_UI_H_

#include <SDL3/SDL.h>

#include "bxr_color.h"
#include "bxr_defs.h"

typedef Uint32 bxr_ui_id_t;

typedef struct bxr_ui_s bxr_ui_t;

typedef enum
{
  BXR_UI_STYLE_WINDOW_BGND,
  BXR_UI_STYLE_WINDOW_BORDER_BGND,
  BXR_UI_STYLE_WINDOW_BORDER_FGND,
  BXR_UI_STYLE_WINDOW_TITLE_BGND,
  BXR_UI_STYLE_WINDOW_TITLE_FGND,
  BXR_UI_STYLE_TEXT_BGND,
  BXR_UI_STYLE_TEXT_FGND,
  BXR_UI_STYLE_DISABLED_TEXT_BGND,
  BXR_UI_STYLE_DISABLED_TEXT_FGND,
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

#endif // BXR_UI_H_
