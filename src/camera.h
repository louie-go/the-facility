#pragma once

#include <stdbool.h>

#include "cglm/cglm.h"
#include "sokol_app.h"

#define WORLD_UP (vec3){0.0f, 1.0f, 0.0f}

typedef struct {
  bool  keys_pressed[SAPP_KEYCODE_MENU+1];
  vec3  position, direction;
  float near, far;
} perspective_camera_t;

void perspective_camera_new(
  vec3 position, vec3 direction, float near, float far, perspective_camera_t *camera);
void perspective_camera_input(
  const sapp_event *event, perspective_camera_t *camera);
void perspective_camera_update(
  float delta_time, perspective_camera_t *camera);
void perspective_camera_perspective(
  float fov_rad, float aspect_ratio, const perspective_camera_t *camera, mat4 *matrix);
