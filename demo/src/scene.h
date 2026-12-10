#ifndef SCENE_H_
#define SCENE_H_

typedef struct scene_s
{
  void (*setup)(void);
  void (*update)(double delta_ms);
  void (*render_game)(double alpha);
  void (*render_ui)(double alpha); // optional, drawn at the window resolution
  void (*teardown)(void);
} scene_t;

extern scene_t SCENE_TITLE, SCENE_LEVEL;

void scene_setup(void);

void scene_update(double delta_ms);

void scene_render_game(double alpha);

void scene_render_ui(double alpha);

void scene_teardown(void);

void scene_go_to(scene_t next);

#endif // SCENE_H_
