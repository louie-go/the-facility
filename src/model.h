#pragma once

#include <stdint.h>

#include "cglm/cglm.h"

#define GLTF_INVALID_INDEX UINT32_MAX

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
  model_primitive_t *primitives;
  uint32_t primitive_count;
} model_mesh_t;

typedef struct {
  mat4 local_transform, world_transform;
  model_node_t *children;
  uint32_t children_count, mesh_index;
  bool dirty_world_transform;
} model_node_t;

typedef struct {
  gltf_mesh_t *meshes;
  ///NOTE: Only root nodes for faster drawing.
  model_node_t *nodes;
  uint32_t node_count;
} model_t;
