#version 330 core

in vec2 vUV;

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

  float startRadius = min(uParams.x, uParams.y);
  float endRadius = max(uParams.y, 0.0001);
  float distanceToLight = length(local) * endRadius;
  float fade = clamp((endRadius - distanceToLight) /
                     max(endRadius - startRadius, 0.0001), 0.0, 1.0);
  FragColor = vec4(uColor.rgb, uColor.a * uParams.z * fade);
}
