/*
  src/gltf.c - A loader for the glTF2.0 model format.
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
  - Implement shadow maps.
*/

#include "gltf.h"

#include <stdlib.h>

#include "cglm/cglm.h"
#include "cgltf.h"

typedef struct {
  const cgltf_data *data;
  gltf_scene_t *scene;
  uint32_t vertex_offset,
    index_offset;
} gltf_loader_state_t;

static gltf_status_t gltf_load_node(const cgltf_node *node, mat4 parent_transform, gltf_node_t *dest, gltf_loader_state_t *state);
static gltf_status_t gltf_load_mesh(const cgltf_mesh *mesh, gltf_loader_state_t *state);
static gltf_status_t gltf_load_primitive(const cgltf_primitive *primitive, const cgltf_mesh *mesh, gltf_loader_state_t *state);
static gltf_status_t gltf_free_node(const gltf_node_t *node);

gltf_status_t gltf_load_scene(const gltf_scene_loader_t *loader, gltf_scene_t *scene) {
  if (!loader || !loader->data || !loader->path || !scene) return GLTF_STATUS_ERROR;

  if (cgltf_load_buffers(loader->cgltf_options, loader->data, loader->path) != cgltf_result_success)
    return GLTF_STATUS_ERROR;
  if (cgltf_validate(loader->data) != cgltf_result_success)
    return GLTF_STATUS_ERROR;

  cgltf_data *data = loader->data;
  cgltf_scene *cgltf_scene = NULL;
  if (data->scene) cgltf_scene = data->scene;
  else if (data->scenes_count > 0) cgltf_scene = &data->scenes[GLTF_DEFAULT_SCENE];

  scene->mesh_count = (uint32_t)data->meshes_count;
  scene->meshes = calloc((size_t)data->meshes_count, sizeof(*scene->meshes));
  if (!scene->meshes) return GLTF_STATUS_OUT_OF_MEMORY;

  scene->node_count = scene->vertex_count = scene->index_count = 0;
  if (cgltf_scene)
    scene->node_count = (uint32_t)cgltf_scene->nodes_count;
  else
    for (cgltf_size n = 0; n < data->nodes_count; n++)
      if (!data->nodes[n].parent) scene->node_count++;

  for (cgltf_size m = 0; m < data->meshes_count; m++) {
    const cgltf_mesh *mesh = &data->meshes[m];
    for (cgltf_size p = 0; p < mesh->primitives_count; p++) {
      const cgltf_primitive *primitive = &mesh->primitives[p];
      if (primitive->type != cgltf_primitive_type_triangles)
        return GLTF_STATUS_ERROR;

      const cgltf_accessor *positions = cgltf_find_accessor(
        primitive, cgltf_attribute_type_position, 0);
      scene->vertex_count += (uint32_t)positions->count;
      scene->index_count += (uint32_t)(primitive->indices ?
        primitive->indices->count : positions->count);
    }
  }

  scene->nodes = calloc((size_t)scene->node_count, sizeof(*scene->nodes));
  if (!scene->nodes) return GLTF_STATUS_OUT_OF_MEMORY;

  scene->vertices = calloc((size_t)scene->vertex_count, sizeof(*scene->vertices));
  if (!scene->vertices) return GLTF_STATUS_OUT_OF_MEMORY;

  scene->indices = calloc((size_t)scene->index_count, sizeof(*scene->indices));
  if (!scene->indices) return GLTF_STATUS_OUT_OF_MEMORY;

  gltf_loader_state_t state = { .data = data, .scene = scene };
  for (cgltf_size m = 0; m < data->meshes_count; m++) {
    gltf_status_t mesh_status = gltf_load_mesh(&data->meshes[m], &state);
    if (mesh_status != GLTF_STATUS_SUCCESS) return mesh_status;
  }

  uint32_t node = 0;
  if (cgltf_scene)
    for (cgltf_size n = 0; n < cgltf_scene->nodes_count; n++) {
      gltf_status_t node_status = gltf_load_node(
        cgltf_scene->nodes[n], GLM_MAT4_IDENTITY, &scene->nodes[node++], &state);
      if (node_status != GLTF_STATUS_SUCCESS) return node_status;
    }
  else
    for (cgltf_size n = 0; n < data->nodes_count; n++) {
      if (data->nodes[n].parent) continue;

      gltf_status_t node_status = gltf_load_node(
        &data->nodes[n], GLM_MAT4_IDENTITY, &scene->nodes[node++], &state);
      if (node_status != GLTF_STATUS_SUCCESS) return node_status;
    }

  return GLTF_STATUS_SUCCESS;
}

static gltf_status_t gltf_load_node(const cgltf_node *node, mat4 parent_transform, gltf_node_t *dest, gltf_loader_state_t *state) {
  if (!state) return GLTF_STATUS_ERROR;

  const cgltf_data *data = state->data;
  const gltf_scene_t *scene = state->scene;
  if (!node || !dest || !data  || !scene || !scene->nodes ||
    !data->nodes || node < data->nodes || node >= data->nodes+data->nodes_count)
    return GLTF_STATUS_ERROR;

  cgltf_node_transform_local(node, (cgltf_float *)dest->local_transform);
  glm_mat4_mul(parent_transform, dest->local_transform, dest->world_transform);

  dest->children_count = (uint32_t)node->children_count;

  if (node->children_count > 0) {
    dest->children = calloc((size_t)node->children_count, sizeof(*dest->children));
    if (!dest->children) return GLTF_STATUS_OUT_OF_MEMORY;
  }

  dest->mesh_index = node->mesh ?
    (uint32_t)(node->mesh-data->meshes) : GLTF_INVALID_INDEX;

  for (cgltf_size c = 0; c < node->children_count; c++) {
    gltf_status_t child_status = gltf_load_node(
      node->children[c], dest->world_transform, &dest->children[c], state);
    if (child_status != GLTF_STATUS_SUCCESS) return child_status;
  }

  return GLTF_STATUS_SUCCESS;
}

static gltf_status_t gltf_load_mesh(const cgltf_mesh *mesh, gltf_loader_state_t *state) {
  if (!state) return GLTF_STATUS_ERROR;

  const cgltf_data *data = state->data;
  const gltf_scene_t *scene = state->scene;
  if (!mesh || !data || !scene || !scene->meshes ||
    !data->meshes || mesh < data->meshes || mesh >= data->meshes+data->meshes_count)
    return GLTF_STATUS_ERROR;

  if (mesh->primitives_count == 0) return GLTF_STATUS_INVALID_DATA;

  gltf_mesh_t *dest = &scene->meshes[mesh - data->meshes];
  if (dest->primitive_count > 0) return GLTF_STATUS_SUCCESS;

  dest->primitive_count = (uint32_t)mesh->primitives_count;
  dest->primitives = calloc((uint32_t)mesh->primitives_count, sizeof(*dest->primitives));
  if (!dest->primitives) return GLTF_STATUS_OUT_OF_MEMORY;

  for (cgltf_size p = 0; p < mesh->primitives_count; p++) {
    gltf_status_t primitive_status = gltf_load_primitive(&mesh->primitives[p], mesh, state);
    if (primitive_status != GLTF_STATUS_SUCCESS) return primitive_status;
  }

  return GLTF_STATUS_SUCCESS;
}

static gltf_status_t gltf_load_primitive(const cgltf_primitive *primitive, const cgltf_mesh *mesh, gltf_loader_state_t *state) {
  if (!state) return GLTF_STATUS_ERROR;

  const cgltf_data *data = state->data;
  const gltf_scene_t *scene = state->scene;
  if (!mesh || !data || !scene || !scene->meshes ||
    !data->meshes || mesh < data->meshes || mesh >= data->meshes+data->meshes_count ||
    !primitive || !mesh->primitives || primitive < mesh->primitives || primitive >= mesh->primitives+mesh->primitives_count)
    return GLTF_STATUS_ERROR;

  const cgltf_accessor *positions = cgltf_find_accessor(
    primitive, cgltf_attribute_type_position, 0);
  const cgltf_accessor *normals = cgltf_find_accessor(
    primitive, cgltf_attribute_type_normal, 0);
  const cgltf_accessor *tangents = cgltf_find_accessor(
    primitive, cgltf_attribute_type_tangent, 0);
  const cgltf_accessor *texcoords = cgltf_find_accessor(
    primitive, cgltf_attribute_type_texcoord, 0);

  if (normals && normals->count < positions->count) return GLTF_STATUS_INVALID_DATA;
  if (tangents && tangents->count < positions->count) return GLTF_STATUS_INVALID_DATA;
  if (texcoords && texcoords->count < positions->count) return GLTF_STATUS_INVALID_DATA;

  uint32_t base_vertex = state->vertex_offset;
  for (cgltf_size v = 0; v < positions->count; v++) {
    gltf_vertex_t *vertex = &scene->vertices[state->vertex_offset++];
    if (!cgltf_accessor_read_float(positions, v, vertex->position, 3))
      return GLTF_STATUS_ERROR;

    if (normals)
      if (!cgltf_accessor_read_float(normals, v, vertex->normal, 3))
        return GLTF_STATUS_ERROR;

    if (tangents)
      if (!cgltf_accessor_read_float(tangents, v, vertex->tangent, 4))
        return GLTF_STATUS_ERROR;

    if (texcoords)
      if (!cgltf_accessor_read_float(texcoords, v, vertex->texcoord, 2))
        return GLTF_STATUS_ERROR;
  }

  gltf_primitive_t *dest = &scene->meshes[
    mesh-data->meshes].primitives[primitive-mesh->primitives];
  dest->index_offset = state->index_offset;
  dest->index_count = (uint32_t)(primitive->indices ?
    primitive->indices->count : positions->count);

  for (uint32_t i = 0; i < dest->index_count; i++) {
    uint32_t index = primitive->indices ?
      (uint32_t)cgltf_accessor_read_index(primitive->indices, i) : i;
    if (index >= positions->count) return GLTF_STATUS_INVALID_DATA;

    scene->indices[state->index_offset++] = base_vertex + index;
  }

  dest->material_index = primitive->material ?
    (uint32_t)(primitive->material-data->materials) : GLTF_INVALID_INDEX;

  return GLTF_STATUS_SUCCESS;
}

gltf_status_t gltf_free_scene(const gltf_scene_t *scene) {
  if (!scene) return GLTF_STATUS_ERROR;

  for (uint32_t m = 0; m < scene->mesh_count; m++)
    free(scene->meshes[m].primitives);
  for (uint32_t n = 0; n < scene->node_count; n++)
    gltf_free_node(&scene->nodes[n]);
  free(scene->meshes);
  free(scene->nodes);
  free(scene->vertices);
  free(scene->indices);

  return GLTF_STATUS_SUCCESS;
}

static gltf_status_t gltf_free_node(const gltf_node_t *node) {
  if (!node) return GLTF_STATUS_ERROR;

  for (uint32_t c = 0; c < node->children_count; c++) {
    gltf_status_t node_status = gltf_free_node(&node->children[c]);
    if (node_status != GLTF_STATUS_SUCCESS) return node_status;
  }
  free(node->children);

  return GLTF_STATUS_SUCCESS;
}
