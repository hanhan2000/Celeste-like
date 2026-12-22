#version 330 core

layout(location = 0) in vec2 aPosition;

layout(std140) uniform PushConstants {
  vec4 uRect;
  vec4 uParams;
  vec4 uColor;
};

out vec2 vLocal;

void main() {
  vLocal = aPosition;
  gl_Position = vec4(uRect.xy + aPosition * uRect.zw, 0.0, 1.0);
}
