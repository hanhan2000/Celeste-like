#version 330 core

in vec2 vUV;

uniform sampler2D uScene;

layout(std140) uniform PushConstants {
  vec4 uParams;
};

out vec4 FragColor;

void main() {
  vec4 color = texture(uScene, vUV);
  color.rgb -= uParams.x * color.a;
  FragColor = color;
}
