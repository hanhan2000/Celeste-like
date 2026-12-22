#version 330 core

in vec2 vUV;

uniform sampler2D uScene;
uniform sampler2D uLight;

layout(std140) uniform PushConstants {
  vec4 uParams;
};

out vec4 FragColor;

void main() {
  vec4 scene = texture(uScene, vUV);
  vec3 light = clamp(texture(uLight, vUV).rgb, 0.0, 1.0);
  float darkness = uParams.x;

  scene.rgb = clamp(
      scene.rgb + (light - vec3(1.0)) * darkness * scene.a,
      0.0, 1.0);

  FragColor = scene;
}
