#include "bxr_font.h"
#include "bxr_assert.h"
#include "bxr_error.h"
#include "bxr_mem.h"

struct bxr_font_s
{
  bxr_image_t image;          // atlas, borrowed (caller destroys it)
  char first_char;            // code of glyph 0, e.g. ' '
  const Uint32 *glyph_widths; // per-glyph width
  size_t glyph_widths_size;
  Uint32 glyph_height;
  Uint32 glyph_pitch;
};

bxr_font_t *
bxr_font_create(bxr_image_t image,
                char first_char,
                const Uint32 *glyph_widths,
                size_t glyph_widths_size,
                Uint32 glyph_height,
                Uint32 glyph_pitch)
{
  BXR_ASSERT(bxr_image_is_valid(image));
  BXR_ASSERT(glyph_widths);
  BXR_ASSERT(glyph_widths_size > 0);
  BXR_ASSERT((unsigned char)first_char + glyph_widths_size <= 256);
  BXR_ASSERT(glyph_height > 0);
  BXR_ASSERT(glyph_pitch > 0);

  // The atlas must hold every glyph cell.
  Uint32 cell_width = (Uint32)bxr_image_get_width(image) / glyph_pitch;
  Uint32 rows       = (glyph_widths_size + glyph_pitch - 1) / glyph_pitch;
  BXR_ASSERT(cell_width > 0);
  BXR_ASSERT(rows * glyph_height <= (Uint32)bxr_image_get_height(image));
  for (size_t i = 0; i < glyph_widths_size; i++) {
    BXR_ASSERT(glyph_widths[i] <= cell_width);
  }

  bxr_font_t *font = NULL;
  BXR_NEW(font);
  if (font == NULL) {
    bxr_set_error("Failed to allocate font");
    return NULL;
  }

  font->image             = image;
  font->glyph_widths      = glyph_widths;
  font->glyph_widths_size = glyph_widths_size;
  font->first_char        = first_char;
  font->glyph_height      = glyph_height;
  font->glyph_pitch       = glyph_pitch;

  return font;
}

void
bxr_font_destroy(bxr_font_t *font)
{
  BXR_ASSERT(font);

  BXR_FREE(font);
}

bxr_image_t
bxr_font_get_image(const bxr_font_t *font)
{
  BXR_ASSERT(font);

  return font->image;
}

bool
bxr_font_get_glyph(const bxr_font_t *font, char c, bxr_rect_t *out)
{
  BXR_ASSERT(font);
  BXR_ASSERT(out);

  int index = (unsigned char)c - (unsigned char)font->first_char;

  if (index < 0 || index >= (int)font->glyph_widths_size) {
    return false;
  }

  Uint32 cell_width = bxr_image_get_width(font->image) / font->glyph_pitch;

  int x = (index % font->glyph_pitch) * cell_width;
  int y = (index / font->glyph_pitch) * font->glyph_height;

  *out = (bxr_rect_t){
    .x = x,
    .y = y,
    .w = font->glyph_widths[index],
    .h = font->glyph_height,
  };

  return true;
}

int
bxr_font_get_glyph_height(const bxr_font_t *font)
{
  return font->glyph_height;
}

bxr_vec2_t
bxr_font_measure(const bxr_font_t *font, const char *text, float scale)
{
  BXR_ASSERT(font);
  BXR_ASSERT(text);

  if (*text == '\0') {
    return (bxr_vec2_t){ 0, 0 };
  }

  Uint32 max_width  = 0;
  Uint32 line_width = 0;
  Uint32 lines      = 1;

  for (const char *p = text; *p != '\0'; p++) {
    // Check newline first: '\n' is usually below `first_char`.
    if (*p == '\n') {
      max_width  = bxr_max(max_width, line_width);
      line_width = 0;
      lines++;
      continue;
    }

    int index = (unsigned char)*p - (unsigned char)font->first_char;

    if (index < 0 || index >= (int)font->glyph_widths_size) {
      continue;
    }

    line_width += font->glyph_widths[index];
  }

  max_width = SDL_max(max_width, line_width);

  return (bxr_vec2_t){
    .x = (float)max_width * scale,
    .y = (float)(lines * font->glyph_height) * scale,
  };
}
