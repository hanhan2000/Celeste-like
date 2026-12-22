#version 330 core

in vec2 vLocal;

layout(std140) uniform PushConstants {
  vec4 uRect;
  vec4 uParams;
  vec4 uColor;
};

out vec4 FragColor;

void main() {
  float startRadius = min(uParams.x, uParams.y);
  float endRadius = max(uParams.y, 0.0001);
  float distanceToLight = length(vLocal) * endRadius;
  float fade = clamp((endRadius - distanceToLight) /
                     max(endRadius - startRadius, 0.0001), 0.0, 1.0);
  FragColor = vec4(uColor.rgb, uColor.a * uParams.z * fade);
}
