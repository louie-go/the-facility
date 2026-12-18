#include <stdio.h>

#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"

#include "camera.h"
#include "model.h"

#include "geometry.glsl.h"

#define TITLE_NAME "The Facility"
#define FOV_DEG 90

void init_cb(void);
void frame_cb(void);
void cleanup_cb(void);
void event_cb(const sapp_event *event);
sapp_desc sokol_main(int argc, char **argv);

struct {
  float aspect_ratio;
} state = {0};

void init_cb(void) {
  sg_setup(&(sg_desc){
    .environment = sglue_environment(),
    .logger.func = slog_func,
  });

  state.aspect_ratio = (float)sapp_width()/sapp_height();
}

void frame_cb(void) {
  char title[128];
  snprintf(title, sizeof(title),
    "%s (%.3f ms)",
    TITLE_NAME, 1000.0f*sapp_frame_duration());

  sapp_set_window_title(title);
}

void cleanup_cb(void) {
  sg_shutdown();
}

void event_cb(const sapp_event *event) {
  if (event->type == SAPP_EVENTTYPE_RESIZED)
    state.aspect_ratio = (float)sapp_width()/sapp_height();
}

sapp_desc sokol_main(int argc, char **argv) {
  (void)argc; (void)argv;
  return (sapp_desc){
    .window_title = TITLE_NAME,
    .width        = 1280,
    .height       = 720,
    .logger.func  = slog_func,
    .init_cb      = init_cb,
    .frame_cb     = frame_cb,
    .cleanup_cb   = cleanup_cb,
    .event_cb     = event_cb,
  };
}
