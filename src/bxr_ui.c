#include "bxr_ui.h"
#include "bxr_assert.h"
#include "bxr_color.h"
#include "bxr_config.h"
#include "bxr_error.h"
#include "bxr_font.h"
#include "bxr_font_default.h"
#include "bxr_math.h"
#include "bxr_mem.h"
#include "bxr_painter.h"
#include "bxr_string.h"

#define BXR_UI_INVALID_ID 0xFFFFFFFF

// Asserts that the caller is between bxr_ui_begin() and bxr_ui_end()
#define BXR_UI_ASSERT_BEGIN_(ui)                                               \
  BXR_ASSERT((ui)->begin                                                       \
             && "must be called between bxr_ui_begin() and bxr_ui_end()")

typedef enum
{
  BXR_UI_COMMAND_JUMP = 1,
  BXR_UI_COMMAND_CLIP,
  BXR_UI_COMMAND_RECT,
  BXR_UI_COMMAND_BOX,
  BXR_UI_COMMAND_TEXT,
  BXR_UI_COMMAND_CONTROL,
  BXR_UI_COMMAND_SIZE
} bxr_ui_command_e_;

typedef struct bxr_ui_command_base_s_
{
  bxr_ui_command_e_ type;
} bxr_ui_command_base_t_;

typedef struct bxr_ui_jump_command_s_
{
  bxr_ui_command_base_t_ base;
  void *dst;
} bxr_ui_jump_command_t_;

typedef struct bxr_ui_clip_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_rect_t rect;
} bxr_ui_clip_command_t_;

typedef struct bxr_ui_rect_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_rect_t rect;
  bxr_color_t color;
} bxr_ui_rect_command_t_;

typedef struct bxr_ui_box_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_rect_t rect;
  bxr_color_t color;
  float thickness;
} bxr_ui_box_command_t_;

typedef struct bxr_ui_text_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_vec2_t pos;
  bxr_color_t color;
  char str[BXR_UI_STR_MAX];
} bxr_ui_text_command_t_;

typedef struct bxr_ui_control_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_rect_t rect;
  bxr_vec2_t pos;
  bxr_color_t color;
  char str[BXR_UI_STR_MAX];
  size_t len;
} bxr_ui_control_command_t_;

typedef union
{
  int type;
  bxr_ui_command_base_t_ base;
  bxr_ui_jump_command_t_ jump;
  bxr_ui_clip_command_t_ clip;
  bxr_ui_rect_command_t_ rect;
  bxr_ui_box_command_t_ box;
  bxr_ui_text_command_t_ text;
  bxr_ui_control_command_t_ control;
} bxr_ui_command_t_;

typedef struct bxr_ui_style_s_
{
  int padding;
  bxr_color_t colors[BXR_UI_STYLE_MAX];
} bxr_ui_style_t_;

typedef struct bxr_ui_style_mod_s_
{
  bxr_color_t colors;
  bxr_color_t prev_colors;
  bxr_ui_style_e style;
} bxr_ui_style_mod_t_;

typedef struct bxr_ui_lru_s_
{
  bxr_ui_id_t id;
  int last_update; // Frame number when this ID was last used
} bxr_ui_lru_t_;

typedef struct bxr_ui_container_s_
{
  bxr_ui_id_t id;
  bxr_ui_command_t_ *head; // Pointer to the first command of the container.
  bxr_ui_command_t_ *tail; // Pointer to the last command of the container.
  bxr_rect_t rect;
  bxr_rect_t body;
  int focused_index; // Widget (rect) focused index.
} bxr_ui_container_t_;

typedef struct bxr_ui_layout_s_
{
  bxr_rect_t body;   // Body of the layout, where elements can be placed.
  bxr_rect_t next;   // The next rect to place an element.
  bxr_vec2_t cursor; // Current position in the layout.
  bxr_vec2_t size;   // Size requested.
  bxr_vec2_t max;    // Max position reached.
  int items_widths[BXR_UI_MAX_LAYOUT_COL]; // widths of the items in the row
  int items_in_row;                        // number of items per row
  int item_index;                          // current item index in the row
  int next_row;                            // y position of the next row
} bxr_ui_layout_t_;

struct bxr_ui_s
{
  bxr_ui_style_t_ _style; // Default style (copied to `style` on init).
  bxr_ui_style_t_ *style; // Current style (can be modified by user).

  bxr_font_t *font; // Engine default font, or the one set by the user.

  // Per-frame stack of commands
  bxr_ui_command_t_ command_stack[BXR_UI_MAX_COMMAND];
  size_t command_stack_top;

  // Per-frame stack of chained IDs
  size_t id_stack_top;
  bxr_ui_id_t id_stack[BXR_UI_MAX_ID];

  // Per-frame stack of style modifiers
  bxr_ui_style_mod_t_ style_mod_stack[BXR_UI_MAX_STYLE_MOD];
  size_t style_mod_stack_top;

  // Per-frame pointer to containers that have no parent (top-level)
  bxr_ui_container_t_ *container_root_stack[BXR_UI_MAX_ROOT_CONTAINER];
  size_t container_root_stack_top;

  // Per-frame pointer to containers that are open
  bxr_ui_container_t_ *container_stack[BXR_UI_MAX_CONTAINER];
  size_t container_stack_top;

  // Per-frame layout
  bxr_ui_layout_t_ layout_stack[BXR_UI_MAX_LAYOUT];
  size_t layout_stack_top;

  // Retained LRU cache (useful to reuse older containers when many windows are
  // open)
  bxr_ui_lru_t_ container_lru[BXR_UI_MAX_CONTAINER];

  // Retained container state (the real data)
  bxr_ui_container_t_ containers[BXR_UI_MAX_CONTAINER];

  // Aging counter
  size_t frame;

  bxr_ui_id_t top_window;

  // Track if the user called bxr_ui_begin()
  bool begin;
};

static bxr_ui_style_t_ default_style = {
  .padding = 4,
  .colors = {
    BXR_COLOR_GRAY_700, /* BXR_UI_STYLE_WINDOW_BACKGROUND */
    BXR_COLOR_GRAY_900, /* BXR_UI_STYLE_WINDOW_BORDER */
    BXR_COLOR_WHITE, /* BXR_UI_STYLE_WINDOW_TITLE */
    BXR_COLOR_GRAY_900, /* BXR_UI_STYLE_WINDOW_TITLE_BACKGROUND */
    BXR_COLOR_WHITE, /* BXR_UI_STYLE_TEXT */
    BXR_COLOR_GRAY_500, /* BXR_UI_STYLE_TEXT_DISABLED */
  },
};

bxr_ui_t *
bxr_ui_create()
{
  bxr_ui_t *ui = NULL;
  BXR_NEW(ui);
  if (ui == NULL) {
    bxr_set_error("Failed to allocate UI context");
    return NULL;
  }

  BXR_MEMSET(ui, 0, sizeof(bxr_ui_t));

  ui->_style = default_style;
  ui->style  = &ui->_style;

  ui->font = bxr_font_default_get();

  ui->top_window = BXR_UI_INVALID_ID;

  return ui;
}

void
bxr_ui_destroy(bxr_ui_t *ui)
{
  if (!ui) {
    return;
  }

  BXR_FREE(ui);
}

void
bxr_ui_begin(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_ASSERT(!ui->begin && "bxr_ui_begin() called twice without bxr_ui_end()");

  ui->style = &ui->_style;

  ui->command_stack_top = 0;

  ui->frame++;

  ui->begin = true;
}

static void
bxr_ui_draw_clip_(bxr_ui_t *ui, bxr_rect_t rect)
{
  if (rect.w <= 0 || rect.h <= 0) {
    bxr_painter_reset_scissor();
    return;
  }

  bxr_painter_scissor((int)rect.x, (int)rect.y, (int)rect.w, (int)rect.h);
}

static void
bxr_ui_draw_rect_(bxr_ui_t *ui, bxr_rect_t rect, bxr_color_t color)
{
  bxr_painter_set_blendmode(BXR_BLENDMODE_BLEND);
  bxr_painter_set_color(color);
  bxr_painter_draw_filled_rect(rect);
  bxr_painter_reset_color();
  bxr_painter_reset_blendmode();
}

static void
bxr_ui_draw_box_(bxr_ui_t *ui,
                 bxr_rect_t rect,
                 bxr_color_t color,
                 float thickness)
{
  bxr_painter_set_blendmode(BXR_BLENDMODE_BLEND);

  bxr_painter_set_color(color);

  // Top line
  bxr_painter_draw_filled_rect((bxr_rect_t){
      .x = rect.x + thickness,
      .y = rect.y,
      .w = rect.w - (2 * thickness),
      .h = thickness,
  });

  // Bottom line
  bxr_painter_draw_filled_rect((bxr_rect_t){
      .x = rect.x + thickness,
      .y = rect.y + rect.h - thickness,
      .w = rect.w - (2 * thickness),
      .h = thickness,
  });

  // Left line
  bxr_painter_draw_filled_rect((bxr_rect_t){
      .x = rect.x,
      .y = rect.y,
      .w = thickness,
      .h = rect.h,
  });

  // Right line
  bxr_painter_draw_filled_rect((bxr_rect_t){
      .x = rect.x + rect.w - thickness,
      .y = rect.y,
      .w = thickness,
      .h = rect.h,
  });

  bxr_painter_reset_color();

  bxr_painter_reset_blendmode();
}

static void
bxr_ui_draw_text_(bxr_ui_t *ui,
                  bxr_vec2_t pos,
                  const char *text,
                  bxr_color_t color)
{
  (void)ui;
  BXR_ASSERT(text);

  // Glyphs are batched and flushed in chunks to limit draw calls.
  enum
  {
    BATCH_SIZE = 64
  };
  bxr_textured_rect_t rects[BATCH_SIZE];
  Uint32 count = 0;

  float line_start  = pos.x;
  float line_height = (float)bxr_font_get_glyph_height(ui->font);

  bxr_painter_set_blendmode(BXR_BLENDMODE_BLEND);
  bxr_painter_set_image(0, bxr_font_get_image(ui->font));
  bxr_painter_set_color(color);

  for (size_t i = 0; text[i] != '\0'; i++) {
    // Check newline first: '\n' is usually below the font's first char.
    if (text[i] == '\n') {
      pos.x = line_start;
      pos.y += line_height;
      continue;
    }

    bxr_rect_t src;
    if (!bxr_font_get_glyph(ui->font, text[i], &src)) {
      continue; // No glyph for this character, skip it.
    }

    rects[count++] = (bxr_textured_rect_t){
      .dst = { .x = pos.x, .y = pos.y, .w = src.w, .h = src.h },
      .src = src,
    };

    pos.x += src.w;

    if (count == BATCH_SIZE) {
      bxr_painter_draw_textured_rects(0, rects, count);
      count = 0;
    }
  }

  if (count > 0) {
    bxr_painter_draw_textured_rects(0, rects, count);
  }

  bxr_painter_reset_color();
  bxr_painter_reset_image(0);
  bxr_painter_reset_blendmode();
}

void
bxr_ui_end(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_ASSERT(ui->begin && "bxr_ui_end() called without bxr_ui_begin()");
  BXR_ASSERT(ui->id_stack_top == 0 && "ui_push_id()/ui_pop_id() missing pair");
  BXR_ASSERT(ui->style_mod_stack_top == 0
             && "ui_style_push()/ui_style_pop() missing pair");

  for (int i = 0; i < ui->command_stack_top; i++) {
    bxr_ui_command_t_ *cmd = &ui->command_stack[i];
    switch (cmd->type) {
    case BXR_UI_COMMAND_CLIP:
      bxr_ui_draw_clip_(ui, cmd->clip.rect);
      break;
    case BXR_UI_COMMAND_RECT:
      bxr_ui_draw_rect_(ui, cmd->rect.rect, cmd->rect.color);
      break;
    case BXR_UI_COMMAND_BOX:
      bxr_ui_draw_box_(ui, cmd->box.rect, cmd->box.color, cmd->box.thickness);
      break;
    case BXR_UI_COMMAND_TEXT:
      bxr_ui_draw_text_(ui, cmd->text.pos, cmd->text.str, cmd->text.color);
      break;
    case BXR_UI_COMMAND_CONTROL:
      // TODO
      break;
    default:
      break;
    }
  }

  ui->command_stack_top = 0;

  ui->begin = false;

  bxr_painter_reset_state();
}

void
bxr_ui_style_push(bxr_ui_t *ui, bxr_ui_style_e style, bxr_color_t color)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
  BXR_ASSERT(style >= 0 && style < BXR_UI_STYLE_MAX);
  BXR_ASSERT(ui->style_mod_stack_top < BXR_UI_MAX_STYLE_MOD);

  bxr_ui_style_mod_t_ *mod = &ui->style_mod_stack[ui->style_mod_stack_top++];

  mod->style       = style;
  mod->colors      = color;
  mod->prev_colors = ui->style->colors[style];

  // Apply the style modification to the current style.
  ui->style->colors[style] = color;
}

void
bxr_ui_style_pop(bxr_ui_t *ui, int count)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
  BXR_ASSERT(count <= ui->style_mod_stack_top);

  int new_top = ui->style_mod_stack_top - count;

  BXR_ASSERT(new_top >= 0
             && "bxr_ui_style_pop() count exceeds the style stack top");

  for (size_t i = ui->style_mod_stack_top; i > new_top; i--) {
    bxr_ui_style_mod_t_ *mod      = &ui->style_mod_stack[i - 1];
    ui->style->colors[mod->style] = mod->prev_colors;
  }

  ui->style_mod_stack_top = new_top;
}

/* 32-bit FNV-1a hash */
#define BXR_HASH_INITIAL 2166136261

static void
bxr_ui_hash_(bxr_ui_id_t *hash, const void *data, int size)
{
  const unsigned char *p = data;
  while (size--) {
    *hash = (*hash ^ *p++) * 16777619;
  }
}

bxr_ui_id_t
bxr_ui_get_id(bxr_ui_t *ui, const void *data, int size)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
  int idx         = ui->id_stack_top;
  bxr_ui_id_t res = (idx > 0) ? ui->id_stack[idx - 1] : BXR_HASH_INITIAL;
  bxr_ui_hash_(&res, data, size);
  return res;
}

void
bxr_ui_push_id(bxr_ui_t *ui, const void *data, int size)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
  BXR_ASSERT(ui->id_stack_top < BXR_UI_MAX_ID);
  ui->id_stack[ui->id_stack_top++] = bxr_ui_get_id(ui, data, size);
}

void
bxr_ui_pop_id(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
  BXR_ASSERT(ui->id_stack_top > 0);
  ui->id_stack_top--;
}

void
bxr_ui_set_font(bxr_ui_t *ui, bxr_font_t *font)
{
  BXR_ASSERT(ui);
  BXR_ASSERT(font);
  ui->font = font;
}

/*
 * Get the next command from the stack and initialize it with the given type.
 * The caller is responsible for filling the rest of the command data.
 */
static bxr_ui_command_t_ *
bxr_ui_command_next_(bxr_ui_t *ui, bxr_ui_command_e_ type)
{
  BXR_ASSERT(ui->command_stack_top < BXR_UI_MAX_COMMAND);

  bxr_ui_command_t_ *cmd
      = (bxr_ui_command_t_ *)&ui->command_stack[ui->command_stack_top++];
  cmd->type = type;
  return cmd;
}

static bxr_ui_command_t_ *
bxr_ui_jump_(bxr_ui_t *ui, bxr_ui_command_t_ *dst)
{
  bxr_ui_command_t_ *cmd = bxr_ui_command_next_(ui, BXR_UI_COMMAND_JUMP);
  cmd->jump.dst          = dst;
  return cmd;
}

static void
bxr_ui_clip_(bxr_ui_t *ui, bxr_rect_t rect)
{
  bxr_ui_command_t_ *cmd = bxr_ui_command_next_(ui, BXR_UI_COMMAND_CLIP);
  cmd->clip.rect         = rect;
}

void
bxr_ui_draw_rect(bxr_ui_t *ui, bxr_rect_t rect, bxr_color_t color)
{
  BXR_ASSERT(ui);
  bxr_ui_command_t_ *cmd = bxr_ui_command_next_(ui, BXR_UI_COMMAND_RECT);
  cmd->rect.rect         = rect;
  cmd->rect.color        = color;
}

void
bxr_ui_draw_box(bxr_ui_t *ui,
                bxr_rect_t rect,
                bxr_color_t color,
                float thickness)
{
  BXR_ASSERT(ui);
  bxr_ui_command_t_ *cmd = bxr_ui_command_next_(ui, BXR_UI_COMMAND_BOX);

  cmd->box.rect      = rect;
  cmd->box.color     = color;
  cmd->box.thickness = thickness;
}

void
bxr_ui_draw_text(bxr_ui_t *ui,
                 bxr_vec2_t pos,
                 const char *str,
                 size_t len,
                 bxr_color_t color)
{
  BXR_ASSERT(ui);
  bxr_ui_command_t_ *cmd = bxr_ui_command_next_(ui, BXR_UI_COMMAND_TEXT);
  cmd->text.pos          = pos;
  cmd->text.color        = color;
  cmd->text.str[BXR_UI_STR_MAX - 1] = '\0';
  bxr_strlcpy(cmd->text.str, str, len + 1);
}

/**
 * Touch the container LRU entry at the given index.
 */
static void
bxr_ui_container_lru_touch_(bxr_ui_t *ui, int index)
{
  ui->container_lru[index].last_update = ui->frame;
}

/*
 * Search the oldest container LRU entry and return its index.
 */
static int
bxr_ui_container_lru_reuse_(bxr_ui_t *ui, bxr_ui_id_t id)
{
  int retval = -1;

  int oldest_frame = ui->frame;
  for (int i = 0; i < BXR_UI_MAX_CONTAINER; i++) {
    if (ui->container_lru[i].last_update < oldest_frame) {
      oldest_frame = ui->container_lru[i].last_update;
      retval       = i;
    }
  }

  BXR_ASSERT(retval != -1 && "No reusable ID found in container LRU");

  ui->container_lru[retval].id = id;
  bxr_ui_container_lru_touch_(ui, retval);

  return retval;
}

/*
 * Search the container LRU for the given ID and return its index, or -1 if not
 * found.
 */
static int
bxr_ui_container_lru_find_(bxr_ui_t *ui, bxr_ui_id_t id)
{
  for (int i = 0; i < BXR_UI_MAX_CONTAINER; i++) {
    if (ui->container_lru[i].id == id) {
      return i;
    }
  }
  return -1;
}

/*
 * Request a container by its ID. If the container is found in the LRU, it's
 * reused and returned. Otherwise, the oldest container in the LRU is reused for
 * the new ID and returned.
 */
static bxr_ui_container_t_ *
bxr_ui_container_lru_request_(bxr_ui_t *ui, bxr_ui_id_t id)
{
  // Try to find the container in the LRU
  int lru_index = bxr_ui_container_lru_find_(ui, id);
  if (lru_index != -1) { // Container found in LRU, reuse it
    bxr_ui_container_lru_touch_(ui, lru_index);
    return &ui->containers[lru_index];
  }

  // Container not found in LRU, reuse the oldest one
  int container_index            = bxr_ui_container_lru_reuse_(ui, id);
  bxr_ui_container_t_ *container = &ui->containers[container_index];
  container->head = container->tail = NULL;
  container->focused_index          = BXR_UI_INVALID_ID;
  return container;
}

/*
 * Push the container in the root stack and in the container stack, so it's
 * considered active and will receive commands, and save the head of the command
 * stack.
 */
static void
bxr_ui_begin_root_container_(bxr_ui_t *ui, bxr_ui_container_t_ *container)
{
  ui->container_root_stack[ui->container_root_stack_top++] = container;
  ui->container_stack[ui->container_stack_top++]           = container;

  container->head = bxr_ui_jump_(ui, container->head);
}

/*
 * Pop the container from the container stack, so it's no longer active and
 * won't receive commands, and save the tail of the command stack.
 */
static void
bxr_ui_end_root_container_(bxr_ui_t *ui)
{
  bxr_ui_container_t_ *container
      = ui->container_stack[--ui->container_stack_top];

  ui->container_root_stack_top--;

  container->tail           = bxr_ui_jump_(ui, container->tail);
  container->head->jump.dst = ui->command_stack + ui->command_stack_top;
}

void
bxr_ui_layout_row(bxr_ui_t *ui,
                  int items_in_row,
                  const int *item_widths,
                  int height)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
}

void
bxr_ui_layout_begin_column(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  bxr_rect_t body = bxr_ui_layout_next(ui);

  bxr_ui_layout_t_ *layout = &ui->layout_stack[ui->layout_stack_top++];
  BXR_MEMSET(layout, 0, sizeof(bxr_ui_layout_t_));

  layout->body = body;
  layout->max  = (bxr_vec2_t){ .x = -0x1000000, .y = -0x1000000 };

  int width = -1;
  bxr_ui_layout_row(ui,
                    1,
                    &width,
                    0); // default to a single column with auto width
}

void
bxr_ui_layout_end_column(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  bxr_ui_layout_t_ *child = &ui->layout_stack[ui->layout_stack_top - 1];

  BXR_ASSERT(ui->layout_stack_top > 1);
  ui->layout_stack_top--;

  bxr_ui_layout_t_ *parent = &ui->layout_stack[ui->layout_stack_top - 1];

  parent->cursor.x = bxr_max(parent->cursor.x,
                             child->cursor.x + child->body.x - parent->body.x);

  parent->next_row = bxr_max(parent->next_row,
                             child->next_row + child->body.y - parent->body.y);

  parent->max.x = bxr_max(parent->max.x, child->max.x);
  parent->max.y = bxr_max(parent->max.y, child->max.y);
}

void
bxr_ui_layout_width(bxr_ui_t *ui, int width)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  bxr_ui_layout_t_ *layout = &ui->layout_stack[ui->layout_stack_top - 1];
  layout->size.x           = width;
}

void
bxr_ui_layout_height(bxr_ui_t *ui, int height)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  bxr_ui_layout_t_ *layout = &ui->layout_stack[ui->layout_stack_top - 1];
  layout->size.y           = height;
}

void
bxr_ui_layout_set_next(bxr_ui_t *ui, bxr_rect_t rect, int relative)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);
}

bxr_rect_t
bxr_ui_layout_next(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  bxr_ui_layout_t_ *layout = &ui->layout_stack[ui->layout_stack_top - 1];

  bxr_rect_t retval = { 0 };

  // Check if we need to move to the next row before getting the next layout
  // rect.
  if (layout->item_index == layout->items_in_row) {
    bxr_ui_layout_row(ui, layout->items_in_row, NULL, layout->size.y);
  }

  // Calculate the rect for the next item in the layout.
  retval.x = layout->cursor.x;
  retval.y = layout->cursor.y;
  retval.w = (layout->items_in_row > 0)
                 ? layout->items_widths[layout->item_index]
                 : layout->size.x;
  retval.h = layout->size.y;

  // Adjust width and height based on size requested.
  if (retval.w == 0) {
    retval.w = layout->size.x;
  }
  if (retval.h == 0) {
    retval.h = layout->size.y;
  }

  // Adjust width and height based on the remaining space.
  if (retval.w < 0) {
    retval.w = layout->body.w - retval.x;
  }
  if (retval.h < 0) {
    retval.h = layout->body.h - retval.y;
  }

  layout->item_index++;

  // Update layout cursor and max position.
  layout->cursor.x += retval.w;

  // This ensures that the next row will be positioned below the current item.
  layout->next_row = bxr_max(layout->next_row, retval.y + retval.h);

  // Apply body offset to the returned rect, so it's positioned correctly in
  // the layout.
  retval.x += layout->body.x;
  retval.y += layout->body.y;

  // Update max position reached in the layout.
  layout->max.x = bxr_max(layout->max.x, retval.x + retval.w);
  layout->max.y = bxr_max(layout->max.y, retval.y + retval.h);

  return retval;
}

int
bxr_ui_begin_window(bxr_ui_t *ui,
                    const char *title,
                    bxr_rect_t rect,
                    bxr_ui_opt_e opts)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  float thickness = 1.0f;

  bxr_ui_id_t id = bxr_ui_get_id(ui, title, strlen(title));
  ui->top_window = id;

  bxr_ui_container_t_ *container = bxr_ui_container_lru_request_(ui, id);
  if (!container) {
    return -1;
  }

  bxr_ui_begin_root_container_(ui, container);

  container->id   = id;
  container->rect = rect;

  if (~opts & BXR_UI_OPT_NO_BORDER) {
    container->body = (bxr_rect_t){ .x = rect.x + thickness,
                                    .y = rect.y + thickness,
                                    .w = rect.w - (thickness * 2),
                                    .h = rect.h - (thickness * 2) };
  } else {
    container->body = rect;
  }

  // TODO focus
  // TODO navigation

  // Set the clipping rectangle to the window's rectangle
  bxr_ui_clip_(ui, container->rect);

  // Draw frame
  if (~opts & BXR_UI_OPT_NO_BACKGROUND) {
    bxr_ui_draw_rect(
        ui, rect, ui->style->colors[BXR_UI_STYLE_WINDOW_BACKGROUND]);
  }

  // Draw border
  if (~opts & BXR_UI_OPT_NO_BORDER) {
    bxr_ui_draw_box(
        ui, rect, ui->style->colors[BXR_UI_STYLE_WINDOW_BORDER], 1.0f);
  }

  // Title
  if (~opts & BXR_UI_OPT_NO_TITLE) {
    int len = (int)bxr_strnlen(title, BXR_UI_STR_MAX);

    float height
        = (ui->style->padding * 2) + bxr_font_get_glyph_height(ui->font);

    bxr_ui_draw_rect(ui,
                     (bxr_rect_t){ .x = container->body.x,
                                   .y = container->body.y,
                                   .w = container->body.w,
                                   .h = height },
                     ui->style->colors[BXR_UI_STYLE_WINDOW_TITLE_BACKGROUND]);

    bxr_vec2_t pos = { .x = rect.x + ui->style->padding,
                       .y = rect.y + ui->style->padding };

    bxr_ui_draw_text(
        ui, pos, title, len, ui->style->colors[BXR_UI_STYLE_WINDOW_TITLE]);
  }

  // Reset clipping to the entire window area for the content
  bxr_ui_clip_(ui, (bxr_rect_t){ .x = 0, .y = 0, .w = -1, .h = -1 });

  // Stack a new layout with the body of the container
  bxr_ui_layout_t_ *layout = &ui->layout_stack[ui->layout_stack_top++];
  BXR_MEMSET(layout, 0, sizeof(bxr_ui_layout_t_));

  layout->body = container->body;
  layout->max  = (bxr_vec2_t){ .x = -0x1000000, .y = -0x1000000 };

  int width = -1;
  bxr_ui_layout_row(ui,
                    1,
                    &width,
                    0); // default to a single column with auto width

  // Auto resize container to fit content
  if (opts & BXR_UI_OPT_AUTO_SIZE) {
    container->rect.w = layout->body.w;
    container->rect.h = layout->body.h;
    container->body.w = layout->body.w;
    container->body.h = layout->body.h;
  }

  return 0;
}

bool
bxr_ui_end_window(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);
  BXR_UI_ASSERT_BEGIN_(ui);

  // TODO focus
  // TODO navigation

  ui->layout_stack_top--;

  bxr_ui_end_root_container_(ui);

  return true;
}
