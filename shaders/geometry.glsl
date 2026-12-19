@vs geometry_vs
layout(binding=0) uniform geometry_params {
  mat4 camera;
};

layout(location=0) in vec4 in_position;

void main() {
  gl_Position = camera * in_position;
}
@end

@fs geometry_fs
layout(location=0) out vec4 out_albedo;

void main() {
  out_albedo = vec4(1.0f);
}
@end

@program geometry geometry_vs geometry_fs
