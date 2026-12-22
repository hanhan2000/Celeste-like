#version 330 core

layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;

layout(std140) uniform PushConstants {
  vec4 uResolution;
  vec4 uMaterial;
};

out vec2 vUV;
out vec4 vColor;

void main() {
  vec2 ndc = aPos / uResolution.xy * 2.0 - 1.0;
  ndc.y = -ndc.y;
  gl_Position = vec4(ndc, 0.0, 1.0);
  vUV = aUV;
  vColor = aColor;
}
