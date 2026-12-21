#version 330 core

in vec2 vUV;

uniform sampler2D uTexture;

layout(std140) uniform PushConstants {
  vec4 uStep;
};

out vec4 FragColor;

void main() {
  const float centerWeight = 0.227027;
  const float nearWeight = 0.316216;
  const float farWeight = 0.070270;

  vec2 step = uStep.xy;
  vec3 color = texture(uTexture, vUV).rgb * centerWeight;
  color += (texture(uTexture, vUV + step).rgb +
            texture(uTexture, vUV - step).rgb) * nearWeight;
  color += (texture(uTexture, vUV + step * 2.0).rgb +
            texture(uTexture, vUV - step * 2.0).rgb) * farWeight;

  FragColor = vec4(color, 1.0);
}
