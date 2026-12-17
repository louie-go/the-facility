#include "camera.h"

#include <math.h>
#include <stdbool.h>

#include "cglm/cglm.h"
#include "sokol_app.h"

void perspective_camera_new(vec3 position, vec3 direction, float near, float far, perspective_camera_t *camera) {
  glm_vec3_copy(position, camera->position);
  glm_vec3_copy(direction, camera->direction);
  camera->near = near;
  camera->far  = far;
}

void perspective_camera_input(const sapp_event *event, perspective_camera_t *camera) {
  if (event->type == SAPP_EVENTTYPE_KEY_DOWN)
    camera->keys_pressed[event->key_code] = true;
  if (event->type == SAPP_EVENTTYPE_KEY_UP)
    camera->keys_pressed[event->key_code] = false;
}

void perspective_camera_update(float delta_time, perspective_camera_t *camera) {
}

void perspective_camera_matrix(float fov_rad, float aspect_ratio, const perspective_camera_t *camera, mat4 *matrix) {
  vec3 target;
  glm_vec3_add(camera->position, camera->direction, target);

  mat4 view;
  glm_lookat(camera->position, target, WORLD_UP, view);

  mat4 projection;
  glm_perspective(
    fov_rad, aspect_ratio, camera->near, camera->far, projection);

  glm_mat4_mul(projection, view, *matrix);
}
