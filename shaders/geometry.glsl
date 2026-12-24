@vs geometry_vs
layout(binding=0) uniform geometry_camera_params { mat4 camera; };
layout(binding=1) uniform geometry_model_params { mat4 model; };

layout(location=0) in vec3 in_position;
layout(location=1) in vec3 in_normal;
layout(location=2) in vec4 in_tangent;
layout(location=3) in vec2 in_texcoord;

layout(location=0) out vec3 normal;
layout(location=1) out vec4 tangent;
layout(location=2) out vec2 uv;

void main() {
  gl_Position = camera * model * vec4(in_position,1.0f);

  normal = normalize(mat3(transpose(inverse(model))) * in_normal);

  vec3 T = mat3(model) * in_tangent.xyz;
  tangent = vec4(normalize(T-normal*dot(T,normal)), in_tangent.w);

  uv = in_texcoord;
}
@end

@fs geometry_fs
layout(location=0) in vec3 normal;
layout(location=1) in vec4 tangent;
layout(location=2) in vec2 uv;

// layout(binding=0) uniform texture2D albedos_tex;
// layout(binding=1) uniform texture2D normals_tex;
// layout(binding=0) uniform sampler smp;

layout(location=0) out vec4 out_albedo;
// layout(location=1) out float out_depth;
// layout(location=2) out vec3 out_normal;

void main() {
  // vec3 tangent_normal =
  //   2.0*texture(sampler2D(normals_tex, smp), uv).rgb - 1.0;
  //
  // vec3 T = normalize(tangent.xyz);
  // vec3 N = normalize(normal);
  // vec3 B = tangent.w * normalize(cross(N,T));
  //
  // out_albedo = texture(sampler2D(albedos_tex,smp), uv);
  // if (out_albedo.a < 0.3f) discard;
  // out_depth = gl_FragCoord.z;
  // out_normal = normalize(
  //   mat3(T,B,N)*tangent_normal);

  out_albedo = vec4(uv, 0.0f, 1.0f);
}
@end

@program geometry geometry_vs geometry_fs
