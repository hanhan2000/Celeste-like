#version 330 core

in vec2 vUV;

uniform sampler2D uSource;

out vec4 FragColor;

void main() {
  vec4 color = texture(uSource, vUV);
  FragColor = vec4(clamp(color.rgb, 0.0, 1.0), color.a);
}
