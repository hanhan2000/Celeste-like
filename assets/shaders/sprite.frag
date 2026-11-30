#version 330 core

in vec2 vUV;
in vec4 vColor;

uniform sampler2D uTexture;
uniform int uUseTexture;

out vec4 FragColor;

void main() {
  vec4 tex = (uUseTexture == 1) ? texture(uTexture, vUV) : vec4(1.0);
  FragColor = texture(uTexture, vUV) * vColor;
}
