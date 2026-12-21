#version 330 core

in vec2 vUV;

uniform sampler2D uScene;
uniform sampler2D uDisplacement;

out vec4 FragColor;

void main() {
  // 原版 Distort.xnb 的 Displace 采样系数；y 取负以适配本引擎向上的 vUV。
  vec2 map = texture(uDisplacement, vUV).rg * 2.0 - 1.0;
  vec2 uv = vUV + vec2(map.x * 0.044, -map.y * 0.078);
  FragColor = texture(uScene, clamp(uv, vec2(0.0), vec2(1.0)));
}
