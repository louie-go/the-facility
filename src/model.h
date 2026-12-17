#pragma once

#include "cglm/cglm.h"
#include "cgltf.h"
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
  // NOTE: for identical meshes, use instances with transformations
  // otherwise just set it to 1
  sg_buffer transforms_buffer;
  uint32_t instances, material_index,
    index_start, index_count;
} mesh_t;

typedef struct {
  material_t *materials;
  mesh_t *meshes;
  sg_buffer transforms_buffer, transforms_staging_buffer,
    vertex_buffer, index_buffer;
  uint32_t instances, material_count, mesh_count;
} model_t;

void model_load(const char *path, uint32_t instances, model_t *model);
// NOTE: instances can be updated and GPU transforms buffer is
// updated through the transforms staging buffer
void model_apply_transforms(uint32_t instances, mat4 *transforms, model_t *model);
void model_draw(const model_t *model, sg_sampler sampler);
void model_destroy(const model_t *model);
