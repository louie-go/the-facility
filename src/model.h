#pragma once

#include "cglm/cglm.h"
#include "sokol_gfx.h"

typedef struct {
  // NOTE: fourth channel (w) is bitangent handedness
  vec4 tangent;
  vec3 position,
    normal;
  vec2 texcoord;
} vertex_t;

typedef struct {
  sg_image image;
  sg_view  view;
} texture_t;

typedef struct {
  texture_t albedos, normals;
} material_t;

typedef struct {
  uint32_t material_index,
    index_start, index_count;
} mesh_t;

typedef struct {
  material_t *materials;
  mesh_t *meshes;
  sg_buffer transform_buffer,
    vertex_buffer, index_buffer;
  uint32_t material_count, mesh_count;
} model_t;

void model_load(const char *path, uint32_t instances, model_t *model);
void model_apply_transforms(uint32_t transforms_count, mat4 *transforms, model_t *model);
void model_draw(const model_t *model, uint32_t instances, sg_sampler sampler);
void model_destroy(const model_t *model);
