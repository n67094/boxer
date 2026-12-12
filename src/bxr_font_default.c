#include "bxr_font_default.h"
#include "bxr_error.h"
#include "bxr_font_default_data.h"
#include "bxr_font_default_internal.h"
#include "bxr_image.h"

static bxr_image_t image_ = { 0 }; // atlas of `font_`, owned by this module
static bxr_font_t *font_  = NULL;  // the default font singleton

bool
bxr_font_default_setup(void)
{
  // The pixels are copied by `bxr_image_create_mem()`, the cast is safe.
  image_ = bxr_image_create_mem(BXR_FONT_DEFAULT_WIDTH,
                                BXR_FONT_DEFAULT_HEIGHT,
                                BXR_PIXEL_FORMAT_RGBA32,
                                (void *)bxr_font_default_pixels,
                                0);
  if (!bxr_image_is_valid(image_)) {
    return bxr_set_error("Failed to create default font image (error: %s)",
                         bxr_get_error());
  }

  font_ = bxr_font_create(image_,
                          BXR_FONT_DEFAULT_FIRST_CHAR,
                          bxr_font_default_widths,
                          BXR_FONT_DEFAULT_GLYPH_COUNT,
                          BXR_FONT_DEFAULT_GLYPH_HEIGHT,
                          BXR_FONT_DEFAULT_GLYPH_PITCH);
  if (font_ == NULL) {
    bxr_font_default_teardown();
    return bxr_set_error("Failed to create default font");
  }

  return true;
}

void
bxr_font_default_teardown(void)
{
  if (font_) {
    bxr_font_destroy(font_);
    font_ = NULL;
  }

  if (bxr_image_is_valid(image_)) {
    bxr_image_destroy(image_);
    image_ = (bxr_image_t){ 0 };
  }
}

bxr_font_t *
bxr_font_default_get(void)
{
  return font_;
}
