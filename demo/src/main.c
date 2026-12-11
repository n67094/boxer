#include <boxer/bxr.h>
#include <boxer/bxr_main.h>

#include "assets.h"
#include "defs.h"
#include "scene.h"

static bxr_game_config_t _config = { 0 };

const bxr_game_config_t *
bxr_game_config(void)
{
  _config.name  = "boxer_demo";
  _config.title = "Skullboy (Boxer Demo)";

  _config.width  = WINDOW_WIDTH;
  _config.height = WINDOW_HEIGHT;

  _config.fullscreen = false;
  _config.resizable  = false;

  _config.vsync   = true;
  _config.max_fps = 0; // only used when vsync is false

  return &_config;
}

void
bxr_game_setup(void)
{
  // Mount the asset archive embedded in the executable
  if (!bxr_asset_mount_memory(assets_data, assets_length, ASSET_MOUNT)) {
    BXR_LOG_ERROR("%s", bxr_get_error());
  }

  bxr_log_enable_colors(true);

  scene_go_to(SCENE_TITLE);
}

void
bxr_game_update(double delta_ms)
{
  scene_update(delta_ms);
}

void
bxr_game_render(double alpha)
{
  // Game, drawn at the virtual resolution and scaled to the window
  if (bxr_painter_begin(WINDOW_VIRTUAL_WIDTH, WINDOW_VIRTUAL_HEIGHT)) {
    // Clear the screen to black before rendering the game scene
    bxr_painter_set_color(BXR_COLOR_BLACK);
    bxr_painter_clear();

    scene_render_game(alpha);

    bxr_painter_end();
  }

  // UI, drawn at the window resolution
  bxr_vec2_t window = bxr_context_get_window_dimensions();
  if (bxr_painter_begin((int)window.x, (int)window.y)) {
    scene_render_ui(alpha);

    bxr_painter_end();
  }
}

void
bxr_game_teardown(void)
{
  scene_teardown();

  bxr_asset_unmount(ASSET_MOUNT);
}
