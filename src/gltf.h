/*
  src/gltf.h - A loader for the glTF2.0 model format.
               Used as an interchange format.

  IMPORTANT NOTES:
  - Only supports DDS textures (see `src/textures.h`).
  - Only supports metallic-roughness base color textures with their factors
    (commonly referred to as albedo textures) and normal textures.
  - Only supports POSITION, NORMAL, TEXCOORD_0 (material textures),
    TEXCOORD_1 (shadow maps), and TANGENT vertex attributes.
  - Only supports TRIANGLES primitive mode.
  - Loads node hierarchies, meshes, and lights, 
    but ignores secondary scenes and cameras.

  PLANNED FEATURES:
  - Skeletal animation and skinning.
  - Morph targets.
  - Draco compression.
  - Meshopt compression.
  - Extending to other primitive modes.
  - GPU Mesh Instancing

  TODOS:
  - Implement materials.
  - Implement lights.
*/

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cglm/cglm.h"
#include "cgltf.h"

#define GLTF_INVALID_INDEX UINT32_MAX
///NOTE: Default scene used when none was specified,
///used for quick debugging. Set to `0` in release
///otherwise it can lead to errors.
#define GLTF_DEFAULT_SCENE 0

typedef struct {
  ///NOTE: The fourth channel (w) is tangent handedness,
  ///reconstructed in the geometry shader (see `shaders/geometry.glsl`).
  vec4 tangent;
  vec3 position, normal;
  vec2 texcoord;
} gltf_vertex_t;

typedef struct {
  uint32_t index_offset, index_count,
    material_index;
} gltf_primitive_t;

typedef struct {
  gltf_primitive_t *primitives;
  uint32_t primitive_count;
} gltf_mesh_t;

typedef struct gltf_node_t {
  mat4 local_transform, world_transform;
  struct gltf_node_t *children;
  uint32_t children_count, mesh_index;
} gltf_node_t;

typedef struct {
  gltf_mesh_t *meshes;
  ///NOTE: Only contains root nodes for
  ///simpler use for wrapping. A.K.A.
  ///It's 2PM and I haven't slept for 24+ hours.
  gltf_node_t *nodes;
  gltf_vertex_t *vertices;
  uint32_t *indices;
  uint32_t mesh_count, node_count,
    vertex_count, index_count;
} gltf_scene_t;

typedef struct {
  const cgltf_options *cgltf_options;
  cgltf_data *data;
  ///NOTE: Path of which `data` was retrieved.
  const char *path;
} gltf_scene_loader_t;

typedef struct {
  const cgltf_data *data;
  gltf_scene_t *scene;
  uint32_t vertex_offset,
    index_offset;
} gltf_loader_state_t;

typedef uint8_t gltf_status_t;
enum {
  GLTF_STATUS_SUCCESS,
  GLTF_STATUS_ERROR,
  GLTF_STATUS_OUT_OF_MEMORY,
  GLTF_STATUS_INVALID_DATA,
};

gltf_status_t gltf_load_scene(const gltf_scene_loader_t *loader, gltf_scene_t *scene);
gltf_status_t gltf_load_node(const cgltf_node *node, mat4 parent_transform, gltf_node_t *dest, gltf_loader_state_t *state);
gltf_status_t gltf_load_mesh(const cgltf_mesh *mesh, gltf_loader_state_t *state);
gltf_status_t gltf_load_primitive(const cgltf_primitive *primitive, const cgltf_mesh *mesh, gltf_loader_state_t *state);
gltf_status_t gltf_free_scene(const gltf_scene_t *scene);
gltf_status_t gltf_free_node(const gltf_node_t *node);
