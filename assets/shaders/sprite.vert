#version 330 core

layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;

uniform vec2 uResolution;
uniform vec4 uRect;

out vec2 vUV;

void main() {
  vec2 pixel = uRect.xy + aPos * uRect.zw;
  vec2 ndc = pixel / uResolution * 2.0 - 1.0;
  ndc.y = -ndc.y;
  gl_Position = vec4(ndc, 0.0, 1.0);
  vUV = aUV;
}
