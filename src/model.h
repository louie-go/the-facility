#pragma once

#include <stdint.h>

#include "cglm/cglm.h"
#include "cgltf.h"
#include "sokol_gfx.h"

#define MODEL_INVALID_INDEX UINT32_MAX

typedef struct {
  ///NOTE: The fourth channel (w) is tangent handedness,
  ///reconstructed in the geometry shader (see `shaders/geometry.glsl`).
  vec4 tangent;
  vec3 position, normal;
  vec2 texcoord;
} model_vertex_t;

typedef struct {
  uint32_t index_offset, index_count,
    material_index;
} model_submesh_t;

typedef struct {
  model_submesh_t *submeshes;
  uint32_t submesh_count;
} model_mesh_t;

typedef struct {
  mat4 local_transform, world_transform;
  uint32_t *children_indices;
  uint32_t children_count, mesh_index;
  bool dirty_world_transform;
} model_node_t;

typedef struct {
  model_mesh_t *meshes;
  ///NOTE: Contains all nodes, not just root nodes
  ///so I don't have to deal with recursion all day.
  model_node_t *nodes;
  sg_buffer vertex_buffer,
    index_buffer;
  uint32_t mesh_count, 
    node_count;
} model_t;

typedef uint8_t model_status_t;
enum {
  MODEL_STATUS_SUCCESS,
  MODEL_STATUS_ERROR,
  MODEL_STATUS_OUT_OF_MEMORY,
};

model_status_t model_load_gltf(const char *path, const cgltf_options *options, model_t *model);
model_status_t model_draw(const model_t *model, const sg_sampler *sampler);
model_status_t model_free(const model_t *model);
