#include "model.h"

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>

#include "cglm/cglm.h"
#include "cgltf.h"
#include "sokol_gfx.h"

typedef struct {
  vertex_t *vertices;
  uint32_t *indices;

  uint32_t vertex_offset,
    index_offset;
} primitive_loader_gltf_t;

static void model_load_counts_gltf(const cgltf_node *node, model_t *model);
static void model_load_primitive_gltf(const cgltf_primitive *primitive, const cgltf_node *node, primitive_loader_gltf_t *loader, mesh_t *dst_mesh, model_t *model);

void model_load_gltf(const char *path, const cgltf_options *options, model_t *model) {
  /************************
   *LOADING AND VALIDATING*
   *         DATA         *
   ************************/
  cgltf_data *data = NULL;

  cgltf_result result = 0;
  if ((result = cgltf_parse_file(options, path, &data)) != cgltf_result_success) return;
  if ((result = cgltf_load_buffers(options, data, path)) != cgltf_result_success) return;
  if ((result = cgltf_validate(data)) != cgltf_result_success) return;

  /************************
   *        MESHES        *
   ************************/
  for (cgltf_size n = 0; n < data->nodes_count; n++)
    model_load_counts_gltf(&data->nodes[n], model);

  model->meshes = calloc(model->mesh_count, sizeof(mesh_t));
  vertex_t *vertices = calloc(model->vertex_count, sizeof(vertex_t));
  uint32_t *indices = calloc(model->index_count, sizeof(uint32_t));

  if (!model->meshes) return;
  if (!vertices) return;
  if (!indices) return;

  primitive_loader_gltf_t primitive_loader = {
    .vertices = vertices,
    .indices = indices,
    .vertex_offset = 0,
    .index_offset = 0,
  };

  uint32_t mesh_offset = 0;
  for (cgltf_size n = 0; n < data->nodes_count; n++) {
    const cgltf_node *node = &data->nodes[n];
    const cgltf_mesh *mesh = node->mesh;
    for (cgltf_size p = 0; p < mesh->primitives_count; p++)
      model_load_primitive_gltf(
        &mesh->primitives[p], node, &primitive_loader, &model->meshes[mesh_offset++], model);
  }

  model->vertex_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = vertices,
    .data.size = sizeof(vertex_t) * (size_t)model->vertex_count,
    .usage.vertex_buffer = true,
  });

  model->index_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = indices,
    .data.size = sizeof(uint32_t) * (size_t)model->index_count,
    .usage.index_buffer = true,
  });

  /************************
   *       CLEANUP        *
   ************************/
  cgltf_free(data);
}

void model_draw(const model_t *model) {
  sg_bindings bindings = {
    .vertex_buffers[0] = model->vertex_buffer,
    .index_buffer = model->index_buffer,
  };

  for (uint32_t m = 0; m < model->mesh_count; m++) {
    const mesh_t *mesh = &model->meshes[m];

    sg_apply_bindings(&bindings);
    sg_draw((int)mesh->index_start, (int)mesh->index_count, 1);
  }
}

void model_destroy(const model_t *model) {
  for (uint32_t m = 0; m < model->material_count; m++) {
    const material_t *material = &model->materials[m];
    for (uint32_t t = 0; t < PBR_TEXTURE_COUNT; t++) {
      const texture_t *texture = &material->pbr_textures[t];
      sg_destroy_view(texture->view);
      sg_destroy_image(texture->image);
    }
  }

  free(model->meshes);
  sg_destroy_buffer(model->vertex_buffer);
  sg_destroy_buffer(model->index_buffer);
}

static void model_load_counts_gltf(const cgltf_node *node, model_t *model) {
  const cgltf_mesh *mesh = node->mesh;

  model->mesh_count += (uint32_t)mesh->primitives_count;
  for (cgltf_size p = 0; p < mesh->primitives_count; p++) {
    const cgltf_primitive *primitive = &mesh->primitives[p];
    if (primitive->type != cgltf_primitive_type_triangles) continue;
    
    const cgltf_accessor *positions = cgltf_find_accessor(
      primitive, cgltf_attribute_type_position, 0);
    model->vertex_count += (size_t)positions->count;
    model->index_count += primitive->indices ?
      (size_t)primitive->indices->count : model->vertex_count;
  }
}

static void model_load_primitive_gltf(
  const cgltf_primitive *primitive,
  const cgltf_node *node,
  primitive_loader_gltf_t *loader,
  mesh_t *dst_mesh,
  model_t *model) {
  const cgltf_accessor *positions = cgltf_find_accessor(
    primitive, cgltf_attribute_type_position, 0);
  const cgltf_accessor *normals = cgltf_find_accessor(
    primitive, cgltf_attribute_type_normal, 0);
  const cgltf_accessor *tangents = cgltf_find_accessor(
    primitive, cgltf_attribute_type_tangent, 0);
  const cgltf_accessor *texcoords = cgltf_find_accessor(
    primitive, cgltf_attribute_type_texcoord, 0);

  if (!normals) {}
  if (!tangents) {}
  if (!texcoords) {}

  if (normals && normals->count < positions->count) return;
  if (tangents && tangents->count < positions->count) return;
  if (texcoords && texcoords->count < positions->count) return;

  mat4 transform = GLM_MAT4_IDENTITY_INIT;
  cgltf_node_transform_world(node, (cgltf_float *)transform);

  mat3 normal_transform = {0};
  glm_mat4_pick3(transform, normal_transform);
  glm_mat3_inv(normal_transform, normal_transform);
  glm_mat3_transpose(normal_transform);

  float tangent_handedness = glm_mat4_det(transform) < 0.0f
    ? -1.0f : 1.0f;

  uint32_t base_vertex = loader->vertex_offset;
  for (cgltf_size v = 0; v < positions->count; v++) {
    vertex_t *vertex = &loader->vertices[loader->vertex_offset++];
    cgltf_accessor_read_float(positions, v, vertex->position, 3);
    glm_mat4_mulv3(transform, vertex->position, 1.0f, vertex->position);

    if (normals)
      cgltf_accessor_read_float(normals, v, vertex->normal, 3);
    glm_mat3_mulv(normal_transform, vertex->normal, vertex->normal);
    glm_vec3_normalize(vertex->normal);

    if (tangents)
      cgltf_accessor_read_float(tangents, v, vertex->tangent, 4);
    vec3 tangent;
    glm_vec3_copy(vertex->tangent, tangent);
    glm_mat4_mulv3(transform, tangent, 0.0f, tangent);
    if (normals)
      glm_vec3_muladds(
        vertex->normal,
        -glm_vec3_dot(vertex->normal, tangent),
        tangent);
    glm_vec3_normalize(tangent);
    glm_vec3_copy(tangent, vertex->tangent);
    vertex->tangent[3] *= tangent_handedness;

    if (texcoords)
      cgltf_accessor_read_float(texcoords, v, vertex->texcoord, 2);
  }

  dst_mesh->index_start = loader->index_offset;
  dst_mesh->index_count = (size_t)(primitive->indices ?
    primitive->indices->count : positions->count);

  for (uint32_t i = 0; i < dst_mesh->index_count; i++)
    loader->indices[loader->index_offset++] = base_vertex +
      (uint32_t)(primitive->indices ?
        cgltf_accessor_read_index(primitive->indices, i) : i);
}
