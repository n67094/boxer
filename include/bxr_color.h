/**
 * File `bxr_color.h`.
 *
 * Copyright (c) 2025 - 2026 nsix. All rights reserved.
 *
 * # Color Utilities
 *
 * RGBA color type (`bxr_color_t`), a set of predefined colors
 * (`BXR_COLOR_WHITE`, `BXR_COLOR_BLACK`, ...) and `bxr_color_create()` to build
 * your own.
 */

#ifndef BXR_COLOR_H_
#define BXR_COLOR_H_

#include <SDL3/SDL.h>

/**
 * ## Typedefs
 */

/**
 * RGBA color with 8 bits per channel, from 0 to 255.
 *
 * `a` is the opacity: 0 is fully transparent, 255 is fully opaque.
 */
typedef struct bxr_color_s
{
  Uint8 r;
  Uint8 g;
  Uint8 b;
  Uint8 a;
} bxr_color_t;

/**
 * ## Macros
 */

/* White */
#define BXR_COLOR_WHITE (bxr_color_t){ .r = 255, .g = 255, .b = 255, .a = 255 }

/* Black */
#define BXR_COLOR_BLACK (bxr_color_t){ .r = 0, .g = 0, .b = 0, .a = 255 }

/* Transparent */
#define BXR_COLOR_TRANSPARENT (bxr_color_t){ .r = 0, .g = 0, .b = 0, .a = 0 }

/* Gray */
#define BXR_COLOR_GRAY BXR_COLOR_GRAY_500
#define BXR_COLOR_GRAY_50                                                      \
  (bxr_color_t){ .r = 242, .g = 242, .b = 242, .a = 255 }
#define BXR_COLOR_GRAY_100                                                     \
  (bxr_color_t){ .r = 230, .g = 230, .b = 230, .a = 255 }
#define BXR_COLOR_GRAY_200                                                     \
  (bxr_color_t){ .r = 204, .g = 204, .b = 204, .a = 255 }
#define BXR_COLOR_GRAY_300                                                     \
  (bxr_color_t){ .r = 179, .g = 179, .b = 179, .a = 255 }
#define BXR_COLOR_GRAY_400                                                     \
  (bxr_color_t){ .r = 153, .g = 153, .b = 153, .a = 255 }
#define BXR_COLOR_GRAY_500                                                     \
  (bxr_color_t){ .r = 128, .g = 128, .b = 128, .a = 255 }
#define BXR_COLOR_GRAY_600                                                     \
  (bxr_color_t){ .r = 102, .g = 102, .b = 102, .a = 255 }
#define BXR_COLOR_GRAY_700 (bxr_color_t){ .r = 77, .g = 77, .b = 77, .a = 255 }
#define BXR_COLOR_GRAY_800 (bxr_color_t){ .r = 51, .g = 51, .b = 51, .a = 255 }
#define BXR_COLOR_GRAY_900 (bxr_color_t){ .r = 26, .g = 26, .b = 26, .a = 255 }

/* Red */
#define BXR_COLOR_RED BXR_COLOR_RED_500
#define BXR_COLOR_RED_50 (bxr_color_t){ .r = 255, .g = 230, .b = 230, .a = 255 }
#define BXR_COLOR_RED_100                                                      \
  (bxr_color_t){ .r = 255, .g = 204, .b = 204, .a = 255 }
#define BXR_COLOR_RED_200                                                      \
  (bxr_color_t){ .r = 255, .g = 153, .b = 153, .a = 255 }
#define BXR_COLOR_RED_300                                                      \
  (bxr_color_t){ .r = 255, .g = 102, .b = 102, .a = 255 }
#define BXR_COLOR_RED_400 (bxr_color_t){ .r = 255, .g = 51, .b = 51, .a = 255 }
#define BXR_COLOR_RED_500 (bxr_color_t){ .r = 255, .g = 0, .b = 0, .a = 255 }
#define BXR_COLOR_RED_600 (bxr_color_t){ .r = 204, .g = 0, .b = 0, .a = 255 }
#define BXR_COLOR_RED_700 (bxr_color_t){ .r = 153, .g = 0, .b = 0, .a = 255 }
#define BXR_COLOR_RED_800 (bxr_color_t){ .r = 102, .g = 0, .b = 0, .a = 255 }
#define BXR_COLOR_RED_900 (bxr_color_t){ .r = 51, .g = 0, .b = 0, .a = 255 }

/* NSIX Red (#ff1744) */
#define BXR_COLOR_NSIX_RED BXR_COLOR_NSIX_RED_500
#define BXR_COLOR_NSIX_RED_50                                                  \
  (bxr_color_t){ .r = 255, .g = 232, .b = 236, .a = 255 }
#define BXR_COLOR_NSIX_RED_100                                                 \
  (bxr_color_t){ .r = 255, .g = 209, .b = 218, .a = 255 }
#define BXR_COLOR_NSIX_RED_200                                                 \
  (bxr_color_t){ .r = 255, .g = 162, .b = 180, .a = 255 }
#define BXR_COLOR_NSIX_RED_300                                                 \
  (bxr_color_t){ .r = 255, .g = 116, .b = 143, .a = 255 }
#define BXR_COLOR_NSIX_RED_400                                                 \
  (bxr_color_t){ .r = 255, .g = 69, .b = 105, .a = 255 }
#define BXR_COLOR_NSIX_RED_500                                                 \
  (bxr_color_t){ .r = 255, .g = 23, .b = 68, .a = 255 }
#define BXR_COLOR_NSIX_RED_600                                                 \
  (bxr_color_t){ .r = 204, .g = 18, .b = 54, .a = 255 }
#define BXR_COLOR_NSIX_RED_700                                                 \
  (bxr_color_t){ .r = 153, .g = 14, .b = 41, .a = 255 }
#define BXR_COLOR_NSIX_RED_800                                                 \
  (bxr_color_t){ .r = 102, .g = 9, .b = 27, .a = 255 }
#define BXR_COLOR_NSIX_RED_900                                                 \
  (bxr_color_t){ .r = 51, .g = 5, .b = 14, .a = 255 }

/* Green */
#define BXR_COLOR_GREEN BXR_COLOR_GREEN_500
#define BXR_COLOR_GREEN_50                                                     \
  (bxr_color_t){ .r = 230, .g = 255, .b = 230, .a = 255 }
#define BXR_COLOR_GREEN_100                                                    \
  (bxr_color_t){ .r = 204, .g = 255, .b = 204, .a = 255 }
#define BXR_COLOR_GREEN_200                                                    \
  (bxr_color_t){ .r = 153, .g = 255, .b = 153, .a = 255 }
#define BXR_COLOR_GREEN_300                                                    \
  (bxr_color_t){ .r = 102, .g = 255, .b = 102, .a = 255 }
#define BXR_COLOR_GREEN_400                                                    \
  (bxr_color_t){ .r = 51, .g = 255, .b = 51, .a = 255 }
#define BXR_COLOR_GREEN_500 (bxr_color_t){ .r = 0, .g = 255, .b = 0, .a = 255 }
#define BXR_COLOR_GREEN_600 (bxr_color_t){ .r = 0, .g = 204, .b = 0, .a = 255 }
#define BXR_COLOR_GREEN_700 (bxr_color_t){ .r = 0, .g = 153, .b = 0, .a = 255 }
#define BXR_COLOR_GREEN_800 (bxr_color_t){ .r = 0, .g = 102, .b = 0, .a = 255 }
#define BXR_COLOR_GREEN_900 (bxr_color_t){ .r = 0, .g = 51, .b = 0, .a = 255 }

/* Blue */
#define BXR_COLOR_BLUE BXR_COLOR_BLUE_500
#define BXR_COLOR_BLUE_50                                                      \
  (bxr_color_t){ .r = 230, .g = 230, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_100                                                     \
  (bxr_color_t){ .r = 204, .g = 204, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_200                                                     \
  (bxr_color_t){ .r = 153, .g = 153, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_300                                                     \
  (bxr_color_t){ .r = 102, .g = 102, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_400 (bxr_color_t){ .r = 51, .g = 51, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_500 (bxr_color_t){ .r = 0, .g = 0, .b = 255, .a = 255 }
#define BXR_COLOR_BLUE_600 (bxr_color_t){ .r = 0, .g = 0, .b = 204, .a = 255 }
#define BXR_COLOR_BLUE_700 (bxr_color_t){ .r = 0, .g = 0, .b = 153, .a = 255 }
#define BXR_COLOR_BLUE_800 (bxr_color_t){ .r = 0, .g = 0, .b = 102, .a = 255 }
#define BXR_COLOR_BLUE_900 (bxr_color_t){ .r = 0, .g = 0, .b = 51, .a = 255 }

/* Magenta */
#define BXR_COLOR_MAGENTA BXR_COLOR_MAGENTA_500
#define BXR_COLOR_MAGENTA_50                                                   \
  (bxr_color_t){ .r = 255, .g = 230, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_100                                                  \
  (bxr_color_t){ .r = 255, .g = 204, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_200                                                  \
  (bxr_color_t){ .r = 255, .g = 153, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_300                                                  \
  (bxr_color_t){ .r = 255, .g = 102, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_400                                                  \
  (bxr_color_t){ .r = 255, .g = 51, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_500                                                  \
  (bxr_color_t){ .r = 255, .g = 0, .b = 255, .a = 255 }
#define BXR_COLOR_MAGENTA_600                                                  \
  (bxr_color_t){ .r = 204, .g = 0, .b = 204, .a = 255 }
#define BXR_COLOR_MAGENTA_700                                                  \
  (bxr_color_t){ .r = 153, .g = 0, .b = 153, .a = 255 }
#define BXR_COLOR_MAGENTA_800                                                  \
  (bxr_color_t){ .r = 102, .g = 0, .b = 102, .a = 255 }
#define BXR_COLOR_MAGENTA_900                                                  \
  (bxr_color_t){ .r = 51, .g = 0, .b = 51, .a = 255 }

/* Cyan */
#define BXR_COLOR_CYAN BXR_COLOR_CYAN_500
#define BXR_COLOR_CYAN_50                                                      \
  (bxr_color_t){ .r = 230, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_100                                                     \
  (bxr_color_t){ .r = 204, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_200                                                     \
  (bxr_color_t){ .r = 153, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_300                                                     \
  (bxr_color_t){ .r = 102, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_400                                                     \
  (bxr_color_t){ .r = 51, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_500 (bxr_color_t){ .r = 0, .g = 255, .b = 255, .a = 255 }
#define BXR_COLOR_CYAN_600 (bxr_color_t){ .r = 0, .g = 204, .b = 204, .a = 255 }
#define BXR_COLOR_CYAN_700 (bxr_color_t){ .r = 0, .g = 153, .b = 153, .a = 255 }
#define BXR_COLOR_CYAN_800 (bxr_color_t){ .r = 0, .g = 102, .b = 102, .a = 255 }
#define BXR_COLOR_CYAN_900 (bxr_color_t){ .r = 0, .g = 51, .b = 51, .a = 255 }

/* Yellow */
#define BXR_COLOR_YELLOW BXR_COLOR_YELLOW_500
#define BXR_COLOR_YELLOW_50                                                    \
  (bxr_color_t){ .r = 255, .g = 255, .b = 230, .a = 255 }
#define BXR_COLOR_YELLOW_100                                                   \
  (bxr_color_t){ .r = 255, .g = 255, .b = 204, .a = 255 }
#define BXR_COLOR_YELLOW_200                                                   \
  (bxr_color_t){ .r = 255, .g = 255, .b = 153, .a = 255 }
#define BXR_COLOR_YELLOW_300                                                   \
  (bxr_color_t){ .r = 255, .g = 255, .b = 102, .a = 255 }
#define BXR_COLOR_YELLOW_400                                                   \
  (bxr_color_t){ .r = 255, .g = 255, .b = 51, .a = 255 }
#define BXR_COLOR_YELLOW_500                                                   \
  (bxr_color_t){ .r = 255, .g = 255, .b = 0, .a = 255 }
#define BXR_COLOR_YELLOW_600                                                   \
  (bxr_color_t){ .r = 204, .g = 204, .b = 0, .a = 255 }
#define BXR_COLOR_YELLOW_700                                                   \
  (bxr_color_t){ .r = 153, .g = 153, .b = 0, .a = 255 }
#define BXR_COLOR_YELLOW_800                                                   \
  (bxr_color_t){ .r = 102, .g = 102, .b = 0, .a = 255 }
#define BXR_COLOR_YELLOW_900 (bxr_color_t){ .r = 51, .g = 51, .b = 0, .a = 255 }

/**
 * Build a color from its channels.
 *
 * `r` red channel, from 0 to 255.
 *
 * `g` green channel, from 0 to 255.
 *
 * `b` blue channel, from 0 to 255.
 *
 * `a` alpha channel, from 0 (transparent) to 255 (opaque).
 *
 * `return` a `bxr_color_t` compound literal, by value.
 */
#define bxr_color_create(r, g, b, a) ((const bxr_color_t){ r, g, b, a })

#endif // BXR_COLOR_H_
