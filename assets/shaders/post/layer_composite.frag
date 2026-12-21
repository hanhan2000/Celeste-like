#version 330 core

in vec2 vUV;

uniform sampler2D uBase;
uniform sampler2D uLayer;

out vec4 FragColor;

void main() {
  // 层目标以预乘 alpha 累积，按 premultiplied over 合成到不透明的基础画面上。
  vec4 base = texture(uBase, vUV);
  vec4 layer = texture(uLayer, vUV);
  FragColor = vec4(layer.rgb + base.rgb * (1.0 - layer.a), 1.0);
}
