#version 330 core

in vec2 vUV;

uniform sampler2D uScene3D;
uniform sampler2D uCanvas2D;

layout(std140) uniform PushConstants {
  vec4 uSceneBackground;
  ivec4 uFlags;
};

out vec4 FragColor;

void main() {
  vec3 sceneLinear = uSceneBackground.rgb;
  if (uFlags.x != 0)
    sceneLinear = max(texture(uScene3D, vUV).rgb, vec3(0.0));
  vec3 sceneColor = pow(sceneLinear, vec3(1.0 / 2.2));

  vec4 canvas = texture(uCanvas2D, vUV);
  vec3 color = canvas.rgb + sceneColor * (1.0 - canvas.a);

  FragColor = vec4(color, 1.0);
}
