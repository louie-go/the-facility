#include "camera.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "cglm/cglm.h"
#include "sokol_app.h"

void perspective_camera_input(const sapp_event *event, perspective_camera_t *camera) {
  if (event->type == SAPP_EVENTTYPE_KEY_DOWN)
    camera->keys_pressed[event->key_code] = true;
  if (event->type == SAPP_EVENTTYPE_KEY_UP)
    camera->keys_pressed[event->key_code] = false;

  if (event->type == SAPP_EVENTTYPE_MOUSE_DOWN) {
    sapp_lock_mouse(true);
  } else if (event->type == SAPP_EVENTTYPE_MOUSE_UP)
    sapp_lock_mouse(false);

  if (event->type == SAPP_EVENTTYPE_MOUSE_MOVE && sapp_mouse_locked()) {
    camera->mouse_dx = event->mouse_dx;
    camera->mouse_dy = event->mouse_dy;
  }

  if (event->type == SAPP_EVENTTYPE_RESIZED)
    camera->aspect_ratio = (float)sapp_width() / (float)sapp_height();

  if (event->type == SAPP_EVENTTYPE_UNFOCUSED) {
    // NOTE: Sets all key presses to false
    memset(camera->keys_pressed, 0,
      sizeof(camera->keys_pressed));
    camera->mouse_dx = 0.0f;
    camera->mouse_dy = 0.0f;
  }
}

void perspective_camera_update(float delta_time, perspective_camera_t *camera) {
  camera->yaw += camera->sensitivity*camera->mouse_dx;
  camera->pitch -= camera->sensitivity*camera->mouse_dy;
  camera->mouse_dx = 0.0f; camera->mouse_dy = 0.0f;
  camera->pitch = glm_clamp(camera->pitch, -camera->pitch_limit, camera->pitch_limit);

  camera->direction[0] = cosf(camera->yaw)*cosf(camera->pitch);
  camera->direction[1] = sinf(camera->pitch);
  camera->direction[2] = sinf(camera->yaw)*cosf(camera->pitch);

  vec3 right;
  glm_vec3_cross(camera->direction, WORLD_UP, right);
  glm_vec3_normalize(right);

  vec3 movement = {0.0f, 0.0f, 0.0f};
  if (camera->keys_pressed[SAPP_KEYCODE_W])
    glm_vec3_add(movement, camera->direction, movement);
  if (camera->keys_pressed[SAPP_KEYCODE_A])
    glm_vec3_sub(movement, right, movement);
  if (camera->keys_pressed[SAPP_KEYCODE_S])
    glm_vec3_sub(movement, camera->direction, movement);
  if (camera->keys_pressed[SAPP_KEYCODE_D])
    glm_vec3_add(movement, right, movement);

  float length = glm_vec3_norm(movement);

  if (length > 0.0f) {
    glm_vec3_scale(movement, camera->speed/length * delta_time, movement);
    glm_vec3_add(camera->position, movement, camera->position);
  }
}

void perspective_camera_matrix(const perspective_camera_t *camera, mat4 *matrix) {
  vec3 target;
  glm_vec3_add(camera->position, camera->direction, target);

  mat4 view;
  glm_lookat(camera->position, target, WORLD_UP, view);

  mat4 projection;
  glm_perspective(
    camera->fov_rad, camera->aspect_ratio, camera->near, camera->far, projection);

  glm_mat4_mul(projection, view, *matrix);
}
