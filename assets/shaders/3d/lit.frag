#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUV;

uniform vec4 uBaseColor;
uniform sampler2D uBaseColorTexture;
uniform int uHasBaseColorTexture;
uniform int uFlipV;
uniform int uTextureSRGB;

uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;

uniform sampler2D uShadowMap;
uniform mat4 uLightSpaceMatrix;
uniform int uHasShadow;

out vec4 FragColor;

float computeShadow(vec3 normal, vec3 lightDirection) {
  vec4 lightSpacePosition =
      uLightSpaceMatrix * vec4(vWorldPosition, 1.0);
  vec3 projected = lightSpacePosition.xyz / lightSpacePosition.w;
  projected = projected * 0.5 + 0.5;

  if (projected.x < 0.0 || projected.x > 1.0 || projected.y < 0.0 ||
      projected.y > 1.0 || projected.z > 1.0)
    return 1.0;

  float bias =
      max(0.0015 * (1.0 - dot(normal, lightDirection)), 0.0004);
  vec2 texelSize = 1.0 / vec2(textureSize(uShadowMap, 0));
  float shadow = 0.0;

  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      float depth = texture(
          uShadowMap, projected.xy + vec2(x, y) * texelSize).r;
      if (projected.z - bias > depth)
        shadow += 1.0;
    }
  }

  return 1.0 - shadow / 9.0;
}

void main() {
  vec3 albedo = uBaseColor.rgb;
  float textureAlpha = 1.0;
  if (uHasBaseColorTexture != 0) {
    vec2 uv = vUV;
    if (uFlipV != 0)
      uv.y = 1.0 - uv.y;

    vec4 sampled = texture(uBaseColorTexture, uv);
    if (uTextureSRGB != 0)
      sampled.rgb = pow(sampled.rgb, vec3(2.2));

    albedo *= sampled.rgb;
    textureAlpha = sampled.a;
  }

  vec3 N = normalize(vNormal);
  vec3 L = normalize(-uLightDirection);
  vec3 V = normalize(uCameraPosition - vWorldPosition);
  vec3 H = normalize(L + V);

  float ndl = max(dot(N, L), 0.0);
  float specular = pow(max(dot(N, H), 0.0), 32.0) * 0.25 * ndl;

  float shadow = 1.0;
  if (uHasShadow != 0)
    shadow = computeShadow(N, L);

  vec3 color =
      albedo * (uAmbientColor + uLightColor * ndl * shadow) +
      uLightColor * specular * shadow;

  FragColor = vec4(color, uBaseColor.a * textureAlpha);
}
