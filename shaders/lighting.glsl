@vs lighting_vs
layout(location=0) in vec2 in_position;

void main() {
  gl_Position = vec4(in_position, 0.0f, 1.0f);
}
@end

@fs lighting_fs
layout(binding=0) uniform texture2D albedos;
layout(binding=1) uniform texture2D depth;
layout(binding=2) uniform texture2D normals;
layout(binding=0) uniform sampler smp;

layout(location=0) out vec4 out_lit;

void main() {
}
@end

@program lighting lighting_vs lighting_fs
