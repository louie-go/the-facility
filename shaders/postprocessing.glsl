@vs postprocessing_vs
layout(location=0) in vec2 in_position;

void main() {
  gl_Position = vec4(in_position, 0.0f, 1.0f);
}
@end

@fs postprocessing_fs
layout(binding=0) uniform texture2D colors;
layout(binding=0) uniform sampler smp;

layout(location=0) out vec4 out_postprocessed;

void main() {
}
@end

@program postprocessing postprocessing_vs postprocessing_fs
