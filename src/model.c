#include "model.h"

#include <stdlib.h>

#include "cglm/cglm.h"
#include "sokol_gfx.h"
#include "stb_image.h"

#include "geometry.glsl.h"

void model_load(const char *path, uint32_t instances, model_t *model);
void model_apply_transforms(uint32_t transforms_count, mat4 *transforms, model_t *model);
void model_draw(const model_t *model, uint32_t instances, sg_sampler sampler);
void model_destroy(const model_t *model);
