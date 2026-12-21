#version 330 core

in vec2 vUV;

uniform sampler2D uScene3D;
uniform sampler2D uCanvas2D;
uniform sampler2D uGlow;

layout(std140) uniform PushConstants {
  vec4 uSceneBackground;
  ivec4 uFlags;
  vec4 uGlowParams;
};

out vec4 FragColor;

void main() {
  vec3 sceneLinear = uSceneBackground.rgb;
  if (uFlags.x != 0)
    sceneLinear = max(texture(uScene3D, vUV).rgb, vec3(0.0));

  if (uFlags.y != 0) {
    vec3 glowColor = max(texture(uGlow, vUV).rgb, vec3(0.0));
    float luma = dot(glowColor, vec3(0.2126, 0.7152, 0.0722));
    float weight = 1.0;
    if (uGlowParams.x > 0.0)
      weight = clamp((luma - uGlowParams.x) / max(luma, 0.0001), 0.0, 1.0);
    sceneLinear += glowColor * weight * uGlowParams.y;
  }

  vec3 sceneColor = pow(sceneLinear, vec3(1.0 / 2.2));

  vec3 color = sceneColor;
  if (uFlags.z != 0) {
    vec4 canvas = texture(uCanvas2D, vUV);
    color = canvas.rgb + sceneColor * (1.0 - canvas.a);
  }

  FragColor = vec4(color, 1.0);
}
