#include "model.h"

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "cglm/cglm.h"
#include "cgltf.h"
#include "sokol_gfx.h"

static texture_t missing_textures[PBR_TEXTURE_COUNT] = {0};

void model_setup(void) {
}

void model_load(const char *path, cgltf_options *options, model_t *model) {
  /************************
   *LOADING AND VALIDATING*
   *         DATA         *
   ************************/
  cgltf_data *data = NULL;

  cgltf_result result = 0;
  if ((result = cgltf_parse_file(options, path, &data)) != cgltf_result_success) {
    fprintf(
      stderr, "Failed to load model %s: (result=%d)\n", path, result);
    return;
  }

  if ((result = cgltf_load_buffers(options, data, path)) != cgltf_result_success) {
    fprintf(
      stderr, "Failed to load model %s: (result=%d)\n", path, result);
    return;
  }

  if ((result = cgltf_validate(data)) != cgltf_result_success) {
    fprintf(
      stderr, "Failed to load model %s: (result=%d)\n", path, result);
    return;
  }

  /************************
   *      MATERIALS       *
   ************************/
  model->materials = calloc((size_t)data->materials_count, sizeof(material_t));
  if (!model->materials) {
    fprintf(
      stderr, "Failed to allocate materials %s: %s\n", path, strerror(errno));
    return;
  }

  for (cgltf_size m = 0; m < data->materials_count; m++) {
    // TODO: materials
  }

  /************************
   *   VERTEX AND INDEX   *
   *        COUNT         *
   ************************/
  size_t vertices_count = 0, indices_count = 0;
  for (cgltf_size m = 0; m < data->meshes_count; m++) {
    const cgltf_mesh *mesh = &data->meshes[m];

    model->mesh_count += (uint32_t)mesh->primitives_count;
    for (cgltf_size p = 0; p < mesh->primitives_count; p++) {
      const cgltf_primitive *primitive = &mesh->primitives[p];
      if (primitive->type != cgltf_primitive_type_triangles) {
        fprintf(
          stderr, "Model primitives must only be triangles, model may come out incomplete: %s\n", path);
        continue;
      }
      if (!primitive->indices) {
        fprintf(
          stderr, "Non-indexed vertices are unsupported, model may come out incomplete: %s\n", path);
        continue;
      }

      const cgltf_accessor *positions = cgltf_find_accessor(
        primitive, cgltf_attribute_type_position, 0);
      vertices_count += (size_t)positions->count;
      indices_count += (size_t)primitive->indices->count;
    }
  }

  /************************
   *        MESHES        *
   ************************/
  model->meshes = calloc((size_t)model->mesh_count, sizeof(mesh_t));
  if (!model->meshes) {
    fprintf(
      stderr, "Failed to allocate meshes %s: %s\n", path, strerror(errno));
    return;
  }

  vertex_t *vertices = calloc(vertices_count, sizeof(vertex_t));
  if (!vertices) {
    fprintf(
      stderr, "Failed to allocate vertices %s: %s\n", path, strerror(errno));
    return;
  }

  uint32_t *indices = calloc(indices_count, sizeof(uint32_t));
  if (!indices) {
    fprintf(
      stderr, "Failed to allocate indices %s: %s\n", path, strerror(errno));
    return;
  }

  uint32_t mesh_offset = 0, vertex_offset = 0, index_offset = 0;
  for (cgltf_size m = 0; m < data->meshes_count; m++) {
    const cgltf_mesh *mesh = &data->meshes[m];
    for (cgltf_size p = 0; p < mesh->primitives_count; p++) {
      const cgltf_primitive *primitive = &mesh->primitives[p];
      if (primitive->type != cgltf_primitive_type_triangles) {
        fprintf(
          stderr, "Model primitives must only be triangles, model may come out incomplete: %s\n", path);
        continue;
      }
      if (!primitive->indices) {
        fprintf(
          stderr, "Non-indexed vertices are unsupported, model may come out incomplete: %s\n", path);
        continue;
      }

      const cgltf_accessor *positions = cgltf_find_accessor(
        primitive, cgltf_attribute_type_position, 0);
      const cgltf_accessor *normals = cgltf_find_accessor(
        primitive, cgltf_attribute_type_normal, 0);
      if (!normals) {
        fprintf(
          stderr, "Model missing normals, model may come out incomplete: %s\n", path);
        continue;
      }
      // const cgltf_accessor *tangents = cgltf_find_accessor(
      //   primitive, cgltf_attribute_type_tangent, 0);
      // if (!tangents) {
      //   fprintf(
      //     stderr, "Model missing tangents, model may come out incomplete: %s\n", path);
      //   continue;
      // }

      const cgltf_accessor *texcoords = cgltf_find_accessor(
        primitive, cgltf_attribute_type_texcoord, 0);
      if (!texcoords) {
        fprintf(
          stderr, "Model missing texcoords, model may come out incomplete: %s\n", path);
        continue;
      }

      for (cgltf_size v = 0; v < positions->count; v++) {
        vertex_t *vertex = &vertices[vertex_offset++];
        cgltf_accessor_read_float(positions, v, vertex->position, 3);
        cgltf_accessor_read_float(normals, v, vertex->normal, 3);
        // cgltf_accessor_read_float(tangents, v, vertex->tangent, 4);
        cgltf_accessor_read_float(texcoords, v, vertex->texcoord, 2);
      }

      mesh_t *dst_mesh = &model->meshes[mesh_offset++];
      dst_mesh->index_start = index_offset;
      dst_mesh->index_count = primitive->indices->count;

      for (cgltf_size i = 0; i < primitive->indices->count; i++)
        indices[index_offset++] = vertex_offset-positions->count +
          cgltf_accessor_read_index(primitive->indices, i);
    }
  }

  model->vertex_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = vertices,
    .data.size = sizeof(vertex_t)*vertices_count,
    .usage.vertex_buffer = true,
  });

  model->index_buffer = sg_make_buffer(&(sg_buffer_desc){
    .data.ptr = indices,
    .data.size = sizeof(uint32_t)*indices_count,
    .usage.index_buffer = true,
  });

  /************************
   *       CLEANUP        *
   ************************/
  free(vertices);
  free(indices);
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
    sg_draw(mesh->index_start, mesh->index_count, 1);
  }
}

void model_destroy(const model_t *model) {
}

void model_shutdown(void) {
}
