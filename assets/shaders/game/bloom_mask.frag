#version 330 core

in vec2 vLocal;

uniform sampler2D uGradient;

layout(std140) uniform PushConstants {
  vec4 uRect;
  vec4 uParams;
  vec4 uColor;
};

out vec4 FragColor;

void main() {
  float mask = texture(uGradient, vLocal * 0.5 + 0.5).a;
  FragColor = vec4(1.0, 1.0, 1.0, mask * uParams.x);
}
