#include "bxr_ui.h"
#include "bxr_assert.h"
#include "bxr_color.h"
#include "bxr_config.h"
#include "bxr_math.h"
#include "bxr_mem.h"
#include "bxr_painter.h"

typedef enum
{
  BXR_UI_COMMAND_JUMP = 1,
  BXR_UI_COMMAND_CLIP,
  BXR_UI_COMMAND_RECT,
  BXR_UI_COMMAND_BOX,
  BXR_UI_COMMAND_TEXT,
  BXR_UI_COMMAND_CONTROL,
  BXR_UI_COMMAND_SIZE
} bxr_ui_commande_e_;

typedef struct bxr_ui_command_base_s_
{
  bxr_ui_commande_e_ type;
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
  bxr_color_t bg_color;
  bxr_color_t fg_color;
} bxr_ui_box_command_t_;

typedef struct bxr_ui_text_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_vec2_t pos;
  bxr_color_t bg_color;
  bxr_color_t fg_color;
  char str[BXR_UI_STR_MAX];
} bxr_ui_text_command_t_;

typedef struct bxr_ui_control_command_s_
{
  bxr_ui_command_base_t_ base;
  bxr_rect_t rect;
  bxr_vec2_t pos;
  bxr_color_t bg_color;
  bxr_color_t fg_color;
  char str[BXR_UI_STR_MAX];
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
  bxr_color_t colors[BXR_UI_STYLE_MAX];
} bxr_ui_style_t_;

typedef struct bxr_ui_style_mod_s_
{
  bxr_color_t colors;
  bxr_color_t prev_colors;
  bxr_ui_style_e style;
} bxr_ui_style_mod_t_;

struct bxr_ui_s
{
  bxr_ui_style_t_ _style; // Default style (copied to `style` on init).
  bxr_ui_style_t_ *style; // Current style (can be modified by user).

  // Stack of commands
  bxr_ui_command_t_ command_stack[BXR_UI_MAX_COMMAND];
  size_t command_stack_top;

  // Stack of IDs chain
  size_t id_stack_top;
  bxr_ui_id_t id_stack[BXR_UI_MAX_ID];

  // Stack style modifier
  bxr_ui_style_mod_t_ style_mod_stack[BXR_UI_STYLE_MOD_MAX];
  size_t style_mod_stack_top;

  // Aging counter
  size_t frame;
};

bxr_ui_t *
bxr_ui_create()
{
  bxr_ui_t *ui = NULL;
  BXR_NEW(ui);

  BXR_MEMSET(ui, 0, sizeof(bxr_ui_t));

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

  ui->style = &ui->_style;

  ui->command_stack_top = 0;

  ui->frame++;
}

void
bxr_ui_end(bxr_ui_t *ui)
{
  BXR_ASSERT(ui);

  for (int i = 0; i < ui->command_stack_top; i++) {
    bxr_ui_command_t_ *cmd = &ui->command_stack[i];
    switch (cmd->type) {
    case BXR_UI_COMMAND_CLIP:
      // TODO
      break;
    case BXR_UI_COMMAND_RECT:
      // TODO
      break;
    case BXR_UI_COMMAND_BOX:
      // TODO
      break;
    case BXR_UI_COMMAND_TEXT:
      // TODO
      break;
    case BXR_UI_COMMAND_CONTROL:
      // TODO
      break;
    default:
      break;
    }
  }

  ui->command_stack_top = 0;
}

void
bxr_ui_style_push(bxr_ui_t *bxr_ui, bxr_ui_style_e style, bxr_color_t color)
{
  BXR_ASSERT(bxr_ui);
  BXR_ASSERT(style >= 0 && style < BXR_UI_STYLE_MAX);
  BXR_ASSERT(bxr_ui->style_mod_stack_top < BXR_UI_STYLE_MOD_MAX);

  bxr_ui_style_mod_t_ *mod
      = &bxr_ui->style_mod_stack[bxr_ui->style_mod_stack_top++];

  mod->style       = style;
  mod->colors      = color;
  mod->prev_colors = bxr_ui->style->colors[style];

  // Apply the style modification to the current style.
  bxr_ui->style->colors[style] = color;
}

void
bxr_ui_style_pop(bxr_ui_t *bxr_ui, int count)
{
  BXR_ASSERT(bxr_ui);
  BXR_ASSERT(count <= bxr_ui->style_mod_stack_top);

  int new_top = bxr_ui->style_mod_stack_top - count;

  BXR_ASSERT(new_top >= 0
             && "bxr_ui_style_pop() count exceeds the style stack top");

  for (size_t i = bxr_ui->style_mod_stack_top; i > new_top; i--) {
    bxr_ui_style_mod_t_ *mod          = &bxr_ui->style_mod_stack[i - 1];
    bxr_ui->style->colors[mod->style] = mod->prev_colors;
  }

  bxr_ui->style_mod_stack_top = new_top;
}

/* 32bit fnv-1a hash */
#define HASH_INITIAL 2166136261

static void
bxr_ui_hash_(bxr_ui_id_t *hash, const void *data, int size)
{
  const unsigned char *p = data;
  while (size--) {
    *hash = (*hash ^ *p++) * 16777619;
  }
}

bxr_ui_id_t
bxr_ui_get_id(bxr_ui_t *bxr_ui, const void *data, int size)
{
  BXR_ASSERT(bxr_ui);
  int idx         = bxr_ui->id_stack_top;
  bxr_ui_id_t res = (idx > 0) ? bxr_ui->id_stack[idx - 1] : HASH_INITIAL;
  bxr_ui_hash_(&res, data, size);
  return res;
}

void
bxr_ui_push_id(bxr_ui_t *bxr_ui, const void *data, int size)
{
  BXR_ASSERT(bxr_ui);
  BXR_ASSERT(bxr_ui->id_stack_top < BXR_UI_STYLE_MOD_MAX);
  bxr_ui->id_stack[bxr_ui->id_stack_top++] = bxr_ui_get_id(bxr_ui, data, size);
}

void
bxr_ui_pop_id(bxr_ui_t *bxr_ui)
{
  BXR_ASSERT(bxr_ui);
  BXR_ASSERT(bxr_ui->id_stack_top > 0);
  bxr_ui->id_stack_top--;
}
