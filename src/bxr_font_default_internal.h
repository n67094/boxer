/**
 * File `bxr_font_default_internal.h`.
 *
 * Copyright (c) 2026 nsix. All rights reserved.
 *
 * # Default font (internal)
 *
 * Engine-only declarations, not installed with the public headers.
 */

#ifndef BXR_FONT_DEFAULT_INTERNAL_H_
#define BXR_FONT_DEFAULT_INTERNAL_H_

#include <SDL3/SDL.h>

#include "bxr_font_default.h"

/**
 * Create the default font singleton from the atlas in
 * `bxr_font_default_data.h`.
 *
 * Must be called after `bxr_image_setup()`.
 *
 * `return` true on success, false otherwise. Call `bxr_get_error()` for more
 * information.
 */
bool bxr_font_default_setup(void);

/**
 * Destroy the default font singleton and its atlas image.
 *
 * Safe to call if the setup failed or was never called.
 */
void bxr_font_default_teardown(void);

#endif // BXR_FONT_DEFAULT_INTERNAL_H_
