@vs geometry_vs
layout(binding=0) uniform geometry_params {
  mat4 camera;
};

layout(location=0) in vec3 in_position;
layout(location=1) in vec3 in_normal;
// layout(location=2) in vec4 in_tangent;
// layout(location=3) in vec2 in_texcoord;
layout(location=2) in vec2 in_texcoord;

layout(location=0) out vec3 normal;
layout(location=1) out vec2 uv;

void main() {
  gl_Position = camera * vec4(vec3(0.00800000037997961f, 0.00800000037997961f, 0.00800000037997961f)*in_position, 1.0f);
  normal = in_normal;
  uv = in_texcoord;
}
@end

@fs geometry_fs
layout(location=0) in vec3 normal;
layout(location=1) in vec2 uv;

layout(location=0) out vec4 out_albedo;

void main() {
  out_albedo = vec4(vec3(1.0f-gl_FragCoord.z), 1.0f);
}
@end

@program geometry geometry_vs geometry_fs
