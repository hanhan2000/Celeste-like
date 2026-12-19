#version 330 core

in vec2 vUV;

uniform vec4 uBaseColor;
uniform sampler2D uBaseColorTexture;
uniform int uHasBaseColorTexture;
uniform int uFlipV;
uniform int uTextureSRGB;

out vec4 FragColor;

void main() {
  vec4 color = uBaseColor;

  if (uHasBaseColorTexture != 0) {
    vec2 uv = vUV;
    if (uFlipV != 0)
      uv.y = 1.0 - uv.y;

    vec4 sampled = texture(uBaseColorTexture, uv);
    if (uTextureSRGB != 0)
      sampled.rgb = pow(sampled.rgb, vec3(2.2));

    color.rgb *= sampled.rgb;
    color.a *= sampled.a;
  }

  FragColor = color;
}
