#version 330 core

in vec2 vUV;

layout(std140) uniform Material {
  vec4 uBaseColor;
  ivec4 uFlags;
};

uniform sampler2D uBaseColorTexture;

out vec4 FragColor;

void main() {
  vec4 color = uBaseColor;

  if (uFlags.x != 0) {
    vec2 uv = vUV;
    if (uFlags.y != 0)
      uv.y = 1.0 - uv.y;

    vec4 sampled = texture(uBaseColorTexture, uv);
    if (uFlags.z != 0)
      sampled.rgb = pow(sampled.rgb, vec3(2.2));

    color.rgb *= sampled.rgb;
    color.a *= sampled.a;
  }

  FragColor = color;
}
