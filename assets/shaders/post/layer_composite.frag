#version 330 core

in vec2 vUV;

uniform sampler2D uBase;
uniform sampler2D uLayer;

out vec4 FragColor;

void main() {
  // 层目标与基础目标都以预乘 alpha 保存，按 premultiplied over 合成。
  vec4 base = texture(uBase, vUV);
  vec4 layer = texture(uLayer, vUV);
  FragColor = vec4(layer.rgb + base.rgb * (1.0 - layer.a),
                   layer.a + base.a * (1.0 - layer.a));
}
