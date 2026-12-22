#pragma once

#include "cglm/cglm.h"
#include "cgltf.h"
#include "sokol_gfx.h"

typedef struct {
  // NOTE: fourth channel (w) is bitangent handedness
  vec4 tangent;
  vec3 position, normal;
  vec2 texcoord;
} vertex_t;

typedef struct {
  sg_image image;
  sg_view view;
} texture_t;

typedef uint8_t pbr_texture;
enum {
  PBR_TEXTURE_ALBEDO,
  PBR_TEXTURE_NORMAL,
  PBR_TEXTURE_COUNT,
};

typedef struct {
  texture_t pbr_textures[PBR_TEXTURE_COUNT];
} material_t;

typedef struct {
  uint32_t index_start, index_count,
    material_index;
} mesh_t;

typedef struct {
  mesh_t *meshes;
  material_t *materials;
  sg_buffer vertex_buffer, index_buffer;
  uint32_t mesh_count, material_count,
    vertex_count, index_count;
} model_t;

void model_setup(void);
void model_load_gltf(const char *path, const cgltf_options *options, model_t *model);
void model_draw(const model_t *model);
void model_destroy(const model_t *model);
void model_shutdown(void);
