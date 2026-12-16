#include <SDL3/SDL.h>

#include <SDL3/SDL_init.h>

#include "bxr.h"
#include "bxr_asset_internal.h"
#include "bxr_audio_internal.h"
#include "bxr_context_internal.h"
#include "bxr_gamepad_internal.h"
#include "bxr_image_internal.h"
#include "bxr_keyboard_internal.h"
#include "bxr_log_internal.h"
#include "bxr_mouse_internal.h"
#include "bxr_painter_internal.h"
#include "bxr_sampler_internal.h"
#include "bxr_shader_internal.h"

#include "bxr_sdl_gp.h"

// Game callbacks, given by the entry point in bxr_main.h.
static bxr_game_callbacks_t game_ = { 0 };

// Log the last error as the reason of the startup failure.
static SDL_AppResult
init_failed_(void)
{
  BXR_LOG_ERROR("Initialization failed: %s", bxr_get_error());
  return SDL_APP_FAILURE;
}

static bool
update_refresh_rate_(bxr_context_t *context)
{
  SDL_DisplayID display_id = SDL_GetDisplayForWindow(context->window);
  if (display_id == 0) {
    BXR_LOG_WARN("Couldn't get display for window: %s", SDL_GetError());
    return false;
  }

  const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(display_id);
  if (mode == NULL) {
    BXR_LOG_WARN("Couldn't get display mode: %s", SDL_GetError());
    return false;
  }

  // SDL reports 0 when the refresh rate is unknown. Frame pacing is then off.
  if (mode->refresh_rate <= 0.0f) {
    BXR_LOG_WARN("Unknown display refresh rate");
    context->refresh_ns = 0;
    return false;
  }

  // Rounded to the nearest nanosecond.
  context->refresh_ns
      = (Uint64)bxr_lround((double)SDL_NS_PER_SECOND / mode->refresh_rate);
  BXR_LOG_INFO("Updated display refresh rate: %.2f Hz (period: %.2f ms)",
               mode->refresh_rate,
               (double)context->refresh_ns / SDL_NS_PER_MS);

  return true;
}

SDL_AppResult
bxr_app_init(const bxr_game_callbacks_t *game, int argc, char **argv)
{
  BXR_ASSERT(game);
  BXR_ASSERT(game->config);
  BXR_ASSERT(game->setup);
  BXR_ASSERT(game->update);
  BXR_ASSERT(game->render);
  BXR_ASSERT(game->teardown);

  game_ = *game;

  const bxr_game_config_t *config = game_.config();

  BXR_ASSERT(config);
  BXR_ASSERT(config->name);
  BXR_ASSERT(config->title);
  BXR_ASSERT(config->width > 0);
  BXR_ASSERT(config->height > 0);
  BXR_ASSERT(config->virtual_width > 0
             && config->virtual_width <= config->width);
  BXR_ASSERT(config->virtual_height > 0
             && config->virtual_height <= config->height);
  BXR_ASSERT(config->fullscreen == true || config->fullscreen == false);
  BXR_ASSERT(config->resizable == true || config->resizable == false);

  bxr_log_setup();

  bxr_context_t *context = bxr_context_get();
  if (!context) {
    return init_failed_();
  }

  context->config.name           = config->name;
  context->config.title          = config->title;
  context->config.width          = config->width;
  context->config.height         = config->height;
  context->config.virtual_width  = config->virtual_width;
  context->config.virtual_height = config->virtual_height;
  context->config.fullscreen     = config->fullscreen;
  context->config.resizable      = config->resizable;
  context->config.vsync          = config->vsync;
  context->config.max_fps        = config->max_fps;

  context->target_delta_ns = BXR_FRAME_UPDATE_DELTA_NS;

  // Without vsync nothing waits for the display, so cap the frame rate.
  // Must be set before SDL_Init, it drives the SDL main callbacks loop.
  if (!config->vsync && config->max_fps > 0) {
    char rate[16];
    SDL_snprintf(rate, sizeof(rate), "%u", config->max_fps);
    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, rate);
  }

// This is set because renderdoc doesn't support wayland
#if defined(__linux__) && defined(DEBUG)
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11");
#endif

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
    bxr_set_error("Couldn't initialize SDL (error: %s)", SDL_GetError());
    return init_failed_();
  }

  int flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;

  flags |= context->config.fullscreen ? SDL_WINDOW_FULLSCREEN : 0;
  flags |= context->config.resizable ? SDL_WINDOW_RESIZABLE : 0;

  // Create a window
  context->window
      = SDL_CreateWindow(config->title, config->width, config->height, flags);
  if (context->window == NULL) {
    bxr_set_error("Failed to create window (error: %s)", SDL_GetError());
    return init_failed_();
  }

  // Create a GPU Device
  context->gpu_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV
                                                | SDL_GPU_SHADERFORMAT_DXIL
                                                | SDL_GPU_SHADERFORMAT_MSL,
                                            true,
                                            NULL);
  if (context->gpu_device == NULL) {
    bxr_set_error("Failed to create GPU Device (error: %s)", SDL_GetError());
    return init_failed_();
  }

  BXR_LOG_INFO("Using GPU Driver: %s",
               SDL_GetGPUDeviceDriver(context->gpu_device));

  // Claime the window for the GPU device
  if (!SDL_ClaimWindowForGPUDevice(context->gpu_device, context->window)) {
    bxr_set_error("Failed to claim window for GPU device (error: %s)",
                  SDL_GetError());
    return init_failed_();
  }

  // Set swapchain parameters. VSYNC is always supported; without vsync prefer
  // MAILBOX (no tearing) over IMMEDIATE (may tear).
  SDL_GPUPresentMode present_mode = SDL_GPU_PRESENTMODE_VSYNC;
  if (!context->config.vsync) {
    if (SDL_WindowSupportsGPUPresentMode(context->gpu_device,
                                         context->window,
                                         SDL_GPU_PRESENTMODE_MAILBOX)) {
      present_mode = SDL_GPU_PRESENTMODE_MAILBOX;
    } else if (SDL_WindowSupportsGPUPresentMode(
                   context->gpu_device,
                   context->window,
                   SDL_GPU_PRESENTMODE_IMMEDIATE)) {
      present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
    }
  }

  if (!SDL_SetGPUSwapchainParameters(context->gpu_device,
                                     context->window,
                                     SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                     present_mode)) {
    BXR_LOG_WARN("Couldn't set present mode, falling back to vsync: %s",
                 SDL_GetError());
    present_mode = SDL_GPU_PRESENTMODE_VSYNC;
    SDL_SetGPUSwapchainParameters(context->gpu_device,
                                  context->window,
                                  SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                  present_mode);
  }

  BXR_LOG_INFO("Present mode: %s",
               present_mode == SDL_GPU_PRESENTMODE_VSYNC     ? "vsync"
               : present_mode == SDL_GPU_PRESENTMODE_MAILBOX ? "mailbox"
                                                             : "immediate");

  context->texture_format
      = SDL_GetGPUSwapchainTextureFormat(context->gpu_device, context->window);

  context->pixel_format
      = SDL_GetPixelFormatFromGPUTextureFormat(context->texture_format);

  BXR_LOG_INFO("Render pixel format: %s",
               SDL_GetPixelFormatName(context->pixel_format));

  if (!update_refresh_rate_(context)) {
    BXR_LOG_WARN("Failed to get display refresh rate, frame pacing is off");
  }

  // --- Init here ---

  bxr_painter_desc_t painter_desc = {
    .max_vertices = 0, // will use default
    .max_commands = 0, // will use default
    .window       = context->window,
    .gpu_device   = context->gpu_device,
  };

  bool is_ok = true;
  is_ok &= bxr_asset_setup(context);
  is_ok &= bxr_keyboard_setup();
  is_ok &= bxr_mouse_setup();
  is_ok &= bxr_gamepad_setup();
  is_ok &= bxr_shader_setup(context);
  is_ok &= bxr_audio_setup();
  is_ok &= bxr_image_setup();
  is_ok &= bxr_sampler_setup();
  is_ok &= bxr_painter_setup(&painter_desc);
  if (!is_ok) {
    return init_failed_();
  }

  // Call user setup
  game_.setup();

  return SDL_APP_CONTINUE;
}

SDL_AppResult
bxr_app_iterate(void)
{
  bxr_context_t *context = bxr_context_get();
  if (!context) {
    BXR_LOG_ERROR("Invalid context in bxr_app_iterate: %s", bxr_get_error());
    return SDL_APP_FAILURE;
  }

  static Uint64 fps            = 0;
  static Uint64 ups            = 0;
  static Uint64 fps_count      = 0;
  static Uint64 ups_count      = 0;
  static Uint64 lag_ns         = 0;
  static Uint64 last_ticks_ns  = 0;
  static Uint64 accumulator_ns = 0; // Track time for FPS counter
  static Sint64 drift_ns       = 0; // Real time not yet charged to the game
  static Uint64 hitch_count    = 0; // Paced frames off the refresh period grid
  static Uint64 frame_sum_ns   = 0; // Measured frame times, for the stats
  static Uint64 frame_max_ns   = 0;
  static Uint64 frame_times_ns[BXR_FRAME_TIME_HISTORY] = { 0 };
  static Uint32 frame_time_index                       = 0;
  static Uint32 frame_time_count                       = 0;
  static bool first_frame                              = true;

  if (first_frame) {
    last_ticks_ns = SDL_GetTicksNS();
    first_frame   = false;
    return SDL_APP_CONTINUE;
  }

  Uint64 current_ticks_ns = SDL_GetTicksNS();
  Uint64 elapsed_ns       = current_ticks_ns - last_ticks_ns;

  last_ticks_ns = current_ticks_ns;

  accumulator_ns += elapsed_ns;
  frame_sum_ns += elapsed_ns;
  frame_max_ns = SDL_max(frame_max_ns, elapsed_ns);

  Uint64 delta_ns   = context->target_delta_ns;
  Uint64 refresh_ns = context->refresh_ns;
  Uint64 max_lag_ns = SDL_max(delta_ns * 5, BXR_FRAME_MAX_LAG_NS);

  // Frame pacing: with vsync each frame is shown for a whole number of
  // refresh periods, but the time measured between two iterations wobbles a
  // lot around it (e.g. 17.8 ms then 8.8 ms on a 13.3 ms screen) as the
  // swapchain does not release the frames at even times. Used as is, that
  // wobble makes the game move by uneven amounts from one shown frame to the
  // next, which shows as a stutter. So the frame time is averaged over the
  // last frames and, when close enough, snapped to a whole number of refresh
  // periods. The difference with the measured time is kept in `drift_ns` and
  // given back one refresh period at a time once it reaches a full one, so the
  // game stays in sync with the real time. The updates themselves always use
  // the fixed `delta_ns` step, `alpha` covers what is left between two steps.
  // Without vsync, or when the refresh rate is unknown, the measured time is
  // used as is.
  Uint64 frame_ns = elapsed_ns;
  if (context->config.vsync && refresh_ns > 0) {
    // Keep the last frame times in a ring buffer. Each one is capped so that
    // a single long stall does not skew the average for the next frames.
    frame_times_ns[frame_time_index] = SDL_min(elapsed_ns, max_lag_ns);
    frame_time_index = (frame_time_index + 1) % BXR_FRAME_TIME_HISTORY;
    frame_time_count = SDL_min(frame_time_count + 1, BXR_FRAME_TIME_HISTORY);

    // Average over the valid entries only (the buffer starts empty).
    Uint64 average_ns = 0;
    for (Uint32 i = 0; i < frame_time_count; ++i) {
      average_ns += frame_times_ns[i];
    }
    average_ns /= frame_time_count;

    // Snap the average to k refresh periods (k = 1..BXR_FRAME_MAX_VSYNC_SNAP)
    // when it is within 1/8 of a period of it. Otherwise the average is used as
    // is.
    bool snapped             = false;
    Uint64 snap_tolerance_ns = refresh_ns / 8;
    frame_ns                 = average_ns;
    for (Uint64 k = 1; k <= BXR_FRAME_MAX_VSYNC_SNAP; ++k) {
      Uint64 target_ns = refresh_ns * k;
      Uint64 diff_ns   = average_ns > target_ns ? average_ns - target_ns
                                                : target_ns - average_ns;
      if (diff_ns <= snap_tolerance_ns) {
        frame_ns = target_ns;
        snapped  = true;
        break;
      }
    }

    // `drift_ns` is the real time not yet charged to the game (negative:
    // charged too much). Once it reaches a whole refresh period, one period is
    // added to or removed from this frame.
    drift_ns += (Sint64)elapsed_ns - (Sint64)frame_ns;
    drift_ns = SDL_clamp(drift_ns, -(Sint64)max_lag_ns, (Sint64)max_lag_ns);

    bool corrected = false;
    if (drift_ns >= (Sint64)refresh_ns) {
      frame_ns += refresh_ns;
      drift_ns -= (Sint64)refresh_ns;
      corrected = true;
    } else if (drift_ns <= -(Sint64)refresh_ns && frame_ns >= refresh_ns) {
      frame_ns -= refresh_ns;
      drift_ns += (Sint64)refresh_ns;
      corrected = true;
    }

    if (!snapped || corrected) {
      ++hitch_count;
    }
  }

  lag_ns += frame_ns;

  // Cap lag to avoid spiral of death
  if (lag_ns > max_lag_ns) {
    BXR_LOG_WARN("High lag detected: %.2f ms, capping to %.2f ms",
                 (double)lag_ns / SDL_NS_PER_MS,
                 (double)max_lag_ns / SDL_NS_PER_MS);
    lag_ns = max_lag_ns;
  }

  // Acquire a command buffer for the current frame
  SDL_GPUCommandBuffer *cmd_buffer
      = SDL_AcquireGPUCommandBuffer(context->gpu_device);
  if (!cmd_buffer) {
    bxr_set_error("Failed to acquire GPU command buffer (error: %s)",
                  SDL_GetError());
    BXR_LOG_ERROR("%s", bxr_get_error());
    return SDL_APP_FAILURE;
  }

  if (!SDL_GPBegin(context->config.virtual_width,
                   context->config.virtual_height)) {
    bxr_set_error("Failed to begin painter frame (error: %s)",
                  SDL_GPGetErrorMessage(SDL_GPGetLastError()));
    BXR_LOG_ERROR("%s", bxr_get_error());
    SDL_CancelGPUCommandBuffer(cmd_buffer);
    return SDL_APP_FAILURE;
  }
  {
    while (lag_ns >= delta_ns) {
      bxr_mouse_begin_frame();
      bxr_gamepad_begin_frame();
      bxr_audio_begin_frame();
      bxr_keyboard_begin_frame();

      // --- Update here (fixed timestep) ---

      game_.update((double)delta_ns / SDL_NS_PER_MS); // this use SDL_GP API

      lag_ns -= delta_ns;
      ++ups_count;
    }

    double alpha = (double)lag_ns / (double)delta_ns;

    // --- Render here (use alpha for interpolation if needed) ---

    game_.render(alpha); // this use SDL_GP API

    // Acquire the swapchain texture for the current frame
    SDL_GPUTexture *swapchain_texture = NULL;

    SDL_WaitAndAcquireGPUSwapchainTexture(
        cmd_buffer, context->window, &swapchain_texture, NULL, NULL);

    if (!swapchain_texture) {
      bxr_set_error("Failed to acquire swapchain texture (error: %s)",
                    SDL_GetError());
      BXR_LOG_ERROR("%s", bxr_get_error());
      SDL_CancelGPUCommandBuffer(cmd_buffer);
      return SDL_APP_FAILURE;
    }

    // Not fatal, the frame is dropped and the next one is tried
    if (!SDL_GPFlush(cmd_buffer, swapchain_texture)) {
      bxr_set_error("Failed to flush painter (error: %s)",
                    SDL_GPGetErrorMessage(SDL_GPGetLastError()));
      BXR_LOG_ERROR("%s", bxr_get_error());
    }
  }
  SDL_GPEnd();
  SDL_SubmitGPUCommandBuffer(cmd_buffer);

  ++fps_count;
  ++context->frame_count;

  // Log the stats once per second:
  // - FPS: frames shown in the last second, with the average and the longest
  //   time between two frames. The longest one shows a single slow frame that
  //   the average hides.
  // - UPS: game updates in the last second. It should match the fixed update
  //   rate (BXR_FRAME_UPDATE_DELTA_NS).
  // - Hitches (vsync only): frames whose time could not be snapped to a whole
  //   number of refresh periods, or that needed a drift correction. These are
  //   the frames where the motion may stutter. With vsync the measured frame
  //   times jump around even when the motion is smooth, so a high longest time
  //   alone does not mean a stutter: look at the hitches instead.
  if (accumulator_ns >= SDL_NS_PER_SECOND) {
    fps = fps_count;
    ups = ups_count;

    double frame_avg_ms
        = fps_count > 0
              ? (double)frame_sum_ns / (double)fps_count / SDL_NS_PER_MS
              : 0.0;
    double frame_max_ms = (double)frame_max_ns / SDL_NS_PER_MS;

    BXR_LOG_INFO("FPS: %" SDL_PRIu64
                 " (avg %.2f ms, max %.2f ms), UPS: %" SDL_PRIu64
                 ", hitches: %" SDL_PRIu64,
                 fps,
                 frame_avg_ms,
                 frame_max_ms,
                 ups,
                 hitch_count);

    fps_count    = 0;
    ups_count    = 0;
    hitch_count  = 0;
    frame_sum_ns = 0;
    frame_max_ns = 0;

    accumulator_ns -= SDL_NS_PER_SECOND;
  }

  return SDL_APP_CONTINUE;
}

SDL_AppResult
bxr_app_event(SDL_Event *event)
{
  BXR_ASSERT(event);

  bxr_context_t *context = bxr_context_get();

  switch (event->type) {
  case SDL_EVENT_GAMEPAD_ADDED:
  case SDL_EVENT_GAMEPAD_REMOVED:
    // Only when a gamepad comes or goes, not on every event
    bxr_gamepad_listen();
    break;
  case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    return SDL_APP_SUCCESS;
  case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    update_refresh_rate_(context);
    break;
  case SDL_EVENT_WINDOW_RESIZED:
    context->config.width  = event->window.data1;
    context->config.height = event->window.data2;
    break;
  case SDL_EVENT_MOUSE_WHEEL:
    bxr_mouse_wheel_motion(event->wheel.x, event->wheel.y);
    break;
  case SDL_EVENT_KEY_DOWN:
    bxr_key_down((bxr_key_e)event->key.scancode);
    break;
  case SDL_EVENT_KEY_UP:
    bxr_key_up((bxr_key_e)event->key.scancode);
    break;
  case SDL_EVENT_MOUSE_MOTION:
    bxr_mouse_motion(event->motion.x, event->motion.y);
    break;
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
    bxr_mouse_button_down((bxr_mouse_e)event->button.button,
                          event->button.clicks);
    break;
  case SDL_EVENT_MOUSE_BUTTON_UP:
    bxr_mouse_button_up((bxr_mouse_e)event->button.button);
    break;
  case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
    SDL_JoystickID id = event->gbutton.which;
    int index         = SDL_GetGamepadPlayerIndexForID(id);
    if (index < 0 || index >= BXR_GAMEPAD_MAX)
      break;
    bxr_gamepad_button_down(index, event->gbutton.button);
  } break;
  case SDL_EVENT_GAMEPAD_BUTTON_UP: {
    SDL_JoystickID id = event->gbutton.which;
    int index         = SDL_GetGamepadPlayerIndexForID(id);
    if (index < 0 || index >= BXR_GAMEPAD_MAX)
      break;
    bxr_gamepad_button_up(index, event->gbutton.button);
  } break;
  case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
    SDL_JoystickID id = event->gaxis.which;
    int index         = SDL_GetGamepadPlayerIndexForID(id);
    if (index < 0 || index >= BXR_GAMEPAD_MAX)
      break;
    bxr_gamepad_axis_motion(index, event->gaxis.axis, event->gaxis.value);
  } break;
  default:
    break;
  case SDL_EVENT_QUIT:
    return SDL_APP_SUCCESS;
  }

  return SDL_APP_CONTINUE;
}

void
bxr_app_quit(SDL_AppResult result)
{
  bxr_context_t *context = bxr_context_get();

  // Not set if startup failed before the callbacks were given
  if (game_.teardown) {
    game_.teardown();
  }

  bxr_audio_teardown();
  bxr_shader_teardown();
  bxr_sampler_teardown();
  bxr_image_teardown();
  bxr_gamepad_teardown();
  bxr_mouse_teardown();
  bxr_keyboard_teardown();
  bxr_asset_teardown();
  bxr_log_teardown();

  bxr_painter_teardown();

  if (context) {
    if (context->gpu_device && context->window) {
      SDL_ReleaseWindowFromGPUDevice(context->gpu_device, context->window);
    }

    if (context->gpu_device) {
      SDL_DestroyGPUDevice(context->gpu_device);
    }

    if (context->window) {
      SDL_DestroyWindow(context->window);
    }
  }

  BXR_FREE(context);
}

void
bxr_quit(void)
{
  SDL_Event quit_event = { 0 };
  quit_event.type      = SDL_EVENT_QUIT;
  if (!SDL_PushEvent(&quit_event)) {
    bxr_set_error("Failed to push quit event (error: %s)", SDL_GetError());
    BXR_LOG_ERROR("%s. Exiting immediately.", bxr_get_error());
    SDL_Quit();
  }
}
