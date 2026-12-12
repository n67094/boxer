/**
 * File `bxr_font.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 *
 * # Font
 *
 * Variable-width bitmap font backed by an atlas image.
 *
 * Glyphs are laid out on a grid of `glyph_pitch` cells per row, each cell
 * `image_width / glyph_pitch` pixels wide and `glyph_height` pixels tall.
 * Glyph `i` maps to character `first_char + i` and has its own width.
 */

#ifndef BXR_FONT_H_
#define BXR_FONT_H_

#include <SDL3/SDL.h>

#include "bxr_image.h"
#include "bxr_math.h"

/**
 * ## Typedefs
 */

/**
 * Handle to a font.
 */
typedef struct bxr_font_s bxr_font_t;

/**
 * ## API
 */

/**
 * Create a font from an atlas image.
 *
 * `image` the atlas image. Must be valid. Borrowed, not destroyed by the font.
 *
 * `first_char` the character code of the first glyph in the atlas, e.g. `' '`.
 *
 * `glyph_widths` the width of each glyph in pixels, indexed from `first_char`.
 * Must not be NULL. Borrowed, must outlive the font.
 *
 * `glyph_widths_size` the number of glyphs, i.e. entries in `glyph_widths`.
 *
 * `glyph_height` the height of every glyph cell in pixels. Must be > 0.
 *
 * `glyph_pitch` the number of glyph cells per atlas row. Must be > 0.
 *
 * `return` the new font, or NULL if allocation failed.
 *
 * **Note**: the caller must free the result with `bxr_font_destroy()`.
 */
BXR_API bxr_font_t *bxr_font_create(bxr_image_t image,
                                    char first_char,
                                    const Uint32 *glyph_widths,
                                    size_t glyph_widths_size,
                                    Uint32 glyph_height,
                                    Uint32 glyph_pitch);

/**
 * Destroy a font and free its memory.
 *
 * The atlas image is not destroyed.
 *
 * `font` the font to destroy. Must not be NULL.
 */
BXR_API void bxr_font_destroy(bxr_font_t *font);

/**
 * Get the atlas image of a font.
 *
 * `font` the font. Must not be NULL.
 *
 * `return` the atlas image.
 */
BXR_API bxr_image_t bxr_font_get_image(const bxr_font_t *font);

/**
 * Get the atlas cell of a character.
 *
 * `font` the font. Must not be NULL.
 *
 * `c` the character to look up.
 *
 * `out` receives the glyph's source rect in the atlas, in pixels. Must not be
 * NULL. Left unchanged when false is returned.
 *
 * `return` true if the character has a glyph in the atlas, false otherwise.
 */
BXR_API bool
bxr_font_get_glyph(const bxr_font_t *font, char c, bxr_rect_t *out);

BXR_API int bxr_font_get_glyph_height(const bxr_font_t *font);

/**
 * Measure the size of a text drawn with a font.
 *
 * `font` the font. Must not be NULL.
 *
 * `text` the NUL-terminated text to measure. Must not be NULL. `'\n'` starts
 * a new line; characters without a glyph are skipped.
 *
 * `scale` the multiplier applied to glyph widths and height.
 *
 * `return` the width of the widest line and the total height of all lines,
 * in pixels, multiplied by `scale`.
 */
BXR_API bxr_vec2_t bxr_font_measure(const bxr_font_t *font,
                                    const char *text,
                                    float scale);

#endif // BXR_FONT_H_
