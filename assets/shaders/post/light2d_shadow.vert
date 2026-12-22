#version 330 core

layout(location = 0) in vec2 aPosition;

layout(std140) uniform PushConstants {
  vec4 uResolution;
};

void main() {
  vec2 ndc = aPosition / uResolution.xy * 2.0 - 1.0;
  ndc.y = -ndc.y;
  gl_Position = vec4(ndc, 0.0, 1.0);
}
