/**
 * @file bxr_font.h
 *
 * @copyright Copyright (c) 2026 nsix. All rights reserved.
 */

#ifndef BXR_FONT_H_
#define BXR_FONT_H_

#include <SDL3/SDL.h>

#include "bxr_image.h"

typedef struct bxr_font_s bxr_font_t;

bxr_font_t *
bxr_font_create(bxr_image_t image, size_t glyph_size, size_t glyph_pitch);

void bxr_font_destroy(bxr_font_t *font);

#endif // BXR_FONT_H_
