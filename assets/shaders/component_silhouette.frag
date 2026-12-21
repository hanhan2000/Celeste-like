#version 330 core

in vec2 vUV;
in vec4 vColor;

uniform sampler2D uTexture;

out vec4 FragColor;

void main() {
  FragColor = vec4(vColor.rgb, texture(uTexture, vUV).a * vColor.a);
}
