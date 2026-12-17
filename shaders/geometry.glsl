@vs geometry_vs
layout(binding=0) uniform geometry_params {
  mat4 camera;
};

layout(location=0) in vec4 in_position;
layout(location=1) in vec3 in_normal;
layout(location=2) in vec3 in_tangent;
layout(location=3) in vec3 in_bitangent;
layout(location=4) in vec2 in_texcoord;
// layout(location=5) in mat4 in_transform;

layout(location=0) out vec2 uv;

void main() {
  // gl_Position = camera * in_transform * in_position;
  gl_Position = camera * in_position;
  uv = in_texcoord;
}
@end

@fs geometry_fs
layout(binding=0) uniform texture2D albedos_tex;
layout(binding=0) uniform sampler geometry_smp;

layout(location=0) in vec2 uv;

layout(location=0) out vec4 out_albedo;

void main() {
  out_albedo = texture(sampler2D(albedos_tex, geometry_smp), uv);
}
@end

@program geometry geometry_vs geometry_fs
