#include <stdio.h>

#include "cglm/cglm.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"

#include "camera.h"
#include "model.h"

#include "geometry.glsl.h"

#define TITLE_NAME "The Facility"
#define CAMERA_FOV_DEG 90
#define CAMERA_NEAR 0.1f
#define CAMERA_FAR 100.0f
#define CAMERA_SPEED 5.0f
#define CAMERA_SENSITIVITY 0.01f
#define CAMERA_PITCH_LIMIT_DEG 89

static void init_cb(void);
static void frame_cb(void);
static void cleanup_cb(void);
static void event_cb(const sapp_event *event);
sapp_desc sokol_main(int argc, char **argv);

static struct {
  perspective_camera_t camera;
  model_t model;

  sg_sampler sampler;
  sg_pipeline pipeline;
  sg_shader shader;
} state = {0};

static void init_cb(void) {
  sg_setup(&(sg_desc){
    .environment = sglue_environment(),
    .logger.func = slog_func,
  });

  model_setup();
  cgltf_options options = {0};
  model_load_gltf(BASE_DIR "assets/Sponza/glTF/Sponza.gltf", &options, &state.model);

  sapp_lock_mouse(true);
  state.camera.near = CAMERA_NEAR;
  state.camera.far = CAMERA_FAR;
  state.camera.aspect_ratio = (float)sapp_width() / (float)sapp_height();
  state.camera.fov_rad = glm_rad(CAMERA_FOV_DEG);
  state.camera.speed = CAMERA_SPEED;
  state.camera.sensitivity = CAMERA_SENSITIVITY;
  state.camera.pitch_limit = glm_rad(CAMERA_PITCH_LIMIT_DEG);

  state.sampler = sg_make_sampler(&(sg_sampler_desc){
    .min_filter = SG_FILTER_LINEAR,
    .mag_filter = SG_FILTER_LINEAR,
    .mipmap_filter = SG_FILTER_LINEAR,
    .wrap_u = SG_WRAP_REPEAT,
    .wrap_v = SG_WRAP_REPEAT,
    .max_anisotropy = 16,
  });

  state.shader = sg_make_shader(
    geometry_shader_desc(sg_query_backend()));
  state.pipeline = sg_make_pipeline(&(sg_pipeline_desc){
    .shader = state.shader,
    .primitive_type = SG_PRIMITIVETYPE_TRIANGLES,
    .index_type = SG_INDEXTYPE_UINT32,
    .face_winding = SG_FACEWINDING_CCW,
    .cull_mode = SG_CULLMODE_NONE,
    .sample_count = 8,
    .layout = {
      .buffers[0] = { .stride = sizeof(vertex_t) },
      .attrs[ATTR_geometry_in_position] = {
        .buffer_index = 0,
        .offset = offsetof(vertex_t, position),
        .format = SG_VERTEXFORMAT_FLOAT3,
      },
      .attrs[ATTR_geometry_in_normal] = {
        .buffer_index = 0,
        .offset = offsetof(vertex_t, normal),
        .format = SG_VERTEXFORMAT_FLOAT3,
      },
      .attrs[ATTR_geometry_in_tangent] = {
        .buffer_index = 0,
        .offset = offsetof(vertex_t, tangent),
        .format = SG_VERTEXFORMAT_FLOAT4,
      },
      .attrs[ATTR_geometry_in_texcoord] = {
        .buffer_index = 0,
        .offset = offsetof(vertex_t, texcoord),
        .format = SG_VERTEXFORMAT_FLOAT2,
      },
    },
    .colors[0].blend = {
      .enabled = true,
      .src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA,
      .dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
      .src_factor_alpha = SG_BLENDFACTOR_ONE,
      .dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
    },
    .depth = {
      .write_enabled = true,
      .compare = SG_COMPAREFUNC_LESS_EQUAL,
    },
  });
}

static void frame_cb(void) {
  double delta_time = sapp_frame_duration();
  perspective_camera_update((float)delta_time, &state.camera);

  sg_begin_pass(&(sg_pass){ .swapchain = sglue_swapchain() });
  sg_apply_pipeline(state.pipeline);
  struct { mat4 camera; } geometry_params = {0};
  perspective_camera_matrix(&state.camera, &geometry_params.camera);
  sg_apply_uniforms(
    UB_geometry_params, &SG_RANGE(geometry_params));
  model_draw(state.sampler, &state.model);
  sg_end_pass();
  sg_commit();

  char title[128];
  snprintf(title, sizeof(title),
    "%s (%.3f ms)",
    TITLE_NAME, 1000.0f*delta_time);

  sapp_set_window_title(title);
}

static void cleanup_cb(void) {
  model_shutdown();
  model_destroy(&state.model);
  sg_destroy_pipeline(state.pipeline);
  sg_destroy_shader(state.shader);
  sg_shutdown();
}

static void event_cb(const sapp_event *event) {
  perspective_camera_input(event, &state.camera);
}

sapp_desc sokol_main(int argc, char **argv) {
  (void)argc; (void)argv;
  return (sapp_desc){
    .window_title = TITLE_NAME,
    .width        = 1280,
    .height       = 720,
    .sample_count = 8,
    .logger.func  = slog_func,
    .init_cb      = init_cb,
    .frame_cb     = frame_cb,
    .cleanup_cb   = cleanup_cb,
    .event_cb     = event_cb,
  };
}
