#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aUV;

layout(std140) uniform Frame {
  mat4 uViewProjection;
  mat4 uLightSpaceMatrix;
  vec4 uCameraPosition;
  vec4 uAmbientColor;
  vec4 uLightDirections[4];
  vec4 uLightColors[4];
  vec4 uParams;
};

layout(std140) uniform PushConstants {
  mat4 uModel;
  mat4 uNormalMatrix;
};

out vec2 vUV;

void main() {
  vUV = aUV;
  gl_Position = uViewProjection * uModel * vec4(aPosition, 1.0);
}
