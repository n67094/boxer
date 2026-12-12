/**
 * File `bxr_font_default.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 *
 * # Default font
 *
 * Built-in font created by the engine at startup.
 *
 * The font is ProggyClean Font Mono of size 7x13 pixels per glyph characters
 * and start at `' '` to `'~'`.
 */

#ifndef BXR_FONT_DEFAULT_H_
#define BXR_FONT_DEFAULT_H_

#include "bxr_font.h"

/**
 * ## API
 */

/**
 * Get the built-in default font.
 *
 * `return` the default font, or `NULL` if the engine is not initialized yet.
 *
 * **Note**: the font is owned by the engine, the caller must not destroy it.
 */
BXR_API bxr_font_t *bxr_font_default_get(void);

#endif // BXR_FONT_DEFAULT_H_
