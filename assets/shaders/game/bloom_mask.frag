#version 330 core

in vec2 vUV;

uniform sampler2D uGradient;

layout(std140) uniform PushConstants {
  vec4 uRect;
  vec4 uParams;
  vec4 uColor;
};

out vec4 FragColor;

void main() {
  vec2 local = (vUV * 2.0 - 1.0 - uRect.xy) / uRect.zw;
  if (any(greaterThan(abs(local), vec2(1.0))))
    discard;

  float mask = texture(uGradient, local * 0.5 + 0.5).a;
  FragColor = vec4(1.0, 1.0, 1.0, mask * uParams.x);
}
