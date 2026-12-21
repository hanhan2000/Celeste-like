#version 330 core

in vec2 vUV;

uniform sampler2D uTexture;

layout(std140) uniform PushConstants {
  vec4 uParams;
};

out vec4 FragColor;

void main() {
  vec3 color = max(texture(uTexture, vUV).rgb, vec3(0.0));
  float luma = dot(color, vec3(0.2126, 0.7152, 0.0722));

  float weight = 1.0;
  if (uParams.x > 0.0)
    weight = clamp((luma - uParams.x) / max(luma, 0.0001), 0.0, 1.0);

  FragColor = vec4(color * weight * uParams.y, 1.0);
}
