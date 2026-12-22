#version 330 core

in vec2 vUV;

uniform sampler2D uScene;
uniform sampler2D uBlurred;
uniform sampler2D uMask;

layout(std140) uniform PushConstants {
  vec4 uParams;
};

out vec4 FragColor;

void main() {
  vec4 scene = texture(uScene, vUV);
  vec3 blurred = texture(uBlurred, vUV).rgb;
  float mask = texture(uMask, vUV).a;

  scene.rgb = clamp(scene.rgb + blurred * mask * uParams.x, 0.0, 1.0);
  FragColor = scene;
}
