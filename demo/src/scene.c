#include "scene.h"

static void
empty()
{
}

scene_t scene = {
  .setup       = empty,
  .update      = empty,
  .render_game = empty,
  .teardown    = empty,
};

void
scene_setup()
{
  scene.setup();
}
void
scene_update(double delta_ms)
{
  scene.update(delta_ms);
}
void
scene_render_game(double alpha)
{
  scene.render_game(alpha);
}
void
scene_render_ui(double alpha)
{
  if (scene.render_ui) {
    scene.render_ui(alpha);
  }
}
void
scene_teardown()
{
  scene.teardown();
}

void
scene_go_to(scene_t next)
{
  scene.teardown();
  scene = next;
  scene.setup();
}
