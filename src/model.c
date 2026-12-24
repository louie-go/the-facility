#include "model.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include "cglm/cglm.h"
#include "cgltf.h"
#include "gltf.h"
#include "sokol_gfx.h"

#include "geometry.glsl.h"

static model_status_t model_load_node_count_gltf(const gltf_node_t *node, model_t *model);
static model_status_t model_load_mesh_gltf(const gltf_mesh_t *mesh, model_mesh_t *dest);
static model_status_t model_load_node_gltf(gltf_node_t *node, uint32_t *node_offset, model_t *model);

model_status_t model_load_gltf(const char *path, const cgltf_options *options, model_t *model) {
  if (!path || !options || !model) return MODEL_STATUS_ERROR;

  cgltf_data* data = NULL;
  cgltf_result result = cgltf_parse_file(options, path, &data);
  if (result != cgltf_result_success) return MODEL_STATUS_ERROR;

  gltf_scene_loader_t loader = { .cgltf_options = options, .data = data, .path = path };

  gltf_scene_t scene = {0};
  gltf_status_t status = gltf_load_scene(&loader, &scene);
  if (status != GLTF_STATUS_SUCCESS) {
    cgltf_free(data);
    gltf_free_scene(&scene);
    return MODEL_STATUS_ERROR;
  }

  cgltf_free(data);

  model->mesh_count = scene.mesh_count;
  model->meshes = calloc(scene.mesh_count, sizeof(*model->meshes));
  if (!model->meshes) {
    gltf_free_scene(&scene);
    return MODEL_STATUS_OUT_OF_MEMORY;
  }

  for (uint32_t m = 0; m < scene.mesh_count; m++) {
    model_status_t mesh_status = model_load_mesh_gltf(&scene.meshes[m], &model->meshes[m]);
    if (mesh_status != MODEL_STATUS_SUCCESS) {
      gltf_free_scene(&scene);
      return mesh_status;
    }
  }

  model->node_count = 0;
  for (uint32_t n = 0; n < scene.node_count; n++)
    model_load_node_count_gltf(&scene.nodes[n], model);
  model->nodes = calloc((size_t)model->node_count, sizeof(*model->nodes));
  if (!model->nodes) {
    gltf_free_scene(&scene);
    return MODEL_STATUS_OUT_OF_MEMORY;
  }

  uint32_t node_offset = 0;
  for (uint32_t n = 0; n < scene.node_count; n++) {
    model_status_t node_status = model_load_node_gltf(&scene.nodes[n], &node_offset, model);
    if (node_status != MODEL_STATUS_SUCCESS) {
      gltf_free_scene(&scene);
      return node_status;
    }
  }

  if (node_offset != model->node_count) {
    gltf_free_scene(&scene);
    return MODEL_STATUS_ERROR;
  }

  model->vertex_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = scene.vertices,
    .data.size = sizeof(*scene.vertices)*scene.vertex_count,
    .usage.vertex_buffer = true,
  });

  model->index_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = scene.indices,
    .data.size = sizeof(*scene.indices)*scene.index_count,
    .usage.index_buffer = true,
  });

  gltf_free_scene(&scene);
  return MODEL_STATUS_SUCCESS;
}

static model_status_t model_load_mesh_gltf(const gltf_mesh_t *mesh, model_mesh_t *dest) {
  if (!mesh || !dest) return MODEL_STATUS_ERROR;

  dest->submesh_count = mesh->primitive_count;
  dest->submeshes = calloc((size_t)mesh->primitive_count, sizeof(*dest->submeshes));
  if (!dest->submeshes) return MODEL_STATUS_OUT_OF_MEMORY;

  for (uint32_t p = 0; p < mesh->primitive_count; p++) {
    dest->submeshes[p].index_offset = mesh->primitives[p].index_offset;
    dest->submeshes[p].index_count = mesh->primitives[p].index_count;
    dest->submeshes[p].material_index = mesh->primitives[p].material_index;
  }

  return MODEL_STATUS_SUCCESS;
}

static model_status_t model_load_node_count_gltf(const gltf_node_t *node, model_t *model) {
  model->node_count++;
  for (uint32_t c = 0; c < node->children_count; c++)
    model_load_node_count_gltf(&node->children[c], model);

  return MODEL_STATUS_SUCCESS;
}

static model_status_t model_load_node_gltf(gltf_node_t *node, uint32_t *node_offset, model_t *model) {
  model_node_t *dest = &model->nodes[(*node_offset)++];
  glm_mat4_copy(node->local_transform, dest->local_transform);
  glm_mat4_copy(node->world_transform, dest->world_transform);
  dest->mesh_index = node->mesh_index;
  dest->dirty_world_transform = false;

  dest->children_count = node->children_count;

  if (node->children_count > 0) {
    dest->children_indices = calloc(node->children_count, sizeof(*dest->children_indices));
    if (!dest->children_indices) return MODEL_STATUS_OUT_OF_MEMORY;
  }

  for (uint32_t c = 0; c < node->children_count; c++) {
    if (*node_offset >= model->node_count) return MODEL_STATUS_ERROR;
    dest->children_indices[c] = *node_offset;

    model_status_t node_status = model_load_node_gltf(
      &node->children[c], node_offset, model);
    if (node_status != MODEL_STATUS_SUCCESS) return node_status;
  }

  return MODEL_STATUS_SUCCESS;
}

model_status_t model_draw(const model_t *model, const sg_sampler *sampler) {
  // assert(model && sampler);

  sg_apply_bindings(&(sg_bindings){
    .vertex_buffers[0] = model->vertex_buffer,
    .index_buffer = model->index_buffer,
  });

  for (uint32_t n = 0; n < model->node_count; n++) {
    model_node_t *node = &model->nodes[n];
    if (node->mesh_index == MODEL_INVALID_INDEX)
      continue;

    assert(node->mesh_index < model->mesh_count);

    const model_mesh_t *mesh = &model->meshes[node->mesh_index];
    for (uint32_t s = 0; s < mesh->submesh_count; s++) {
      const model_submesh_t *submesh = &mesh->submeshes[s];

      geometry_model_params_t geometry_model_params = {0};
      glm_mat4_copy(node->world_transform, (vec4 *)geometry_model_params.model);
      ///TODO: Update world transform and children world transform when
      ///`node->dirty_world_transform` is `true`
      sg_apply_uniforms(UB_geometry_model_params, &SG_RANGE(geometry_model_params));
      sg_draw(submesh->index_offset, submesh->index_count, 1);
    }
  }

  return MODEL_STATUS_SUCCESS;
}

model_status_t model_free(const model_t *model) {
  assert(model);

  for (uint32_t m = 0; m < model->mesh_count; m++)
    free(model->meshes[m].submeshes);
  for (uint32_t n = 0; n < model->node_count; n++)
    free(model->nodes[n].children_indices);
  free(model->meshes);
  free(model->nodes);
  sg_destroy_buffer(model->vertex_buffer);
  sg_destroy_buffer(model->index_buffer);
  return MODEL_STATUS_SUCCESS;
}
