#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUV;

layout(std140) uniform Frame {
  mat4 uViewProjection;
  mat4 uLightSpaceMatrix;
  vec4 uCameraPosition;
  vec4 uAmbientColor;
  vec4 uLightDirections[4];
  vec4 uLightColors[4];
  vec4 uParams;
};

layout(std140) uniform Material {
  vec4 uBaseColor;
  ivec4 uFlags;
};

uniform sampler2D uBaseColorTexture;
uniform sampler2D uShadowMap;

const int MAX_DIRECTIONAL_LIGHTS = 4;

out vec4 FragColor;

float computeShadow(vec3 normal, vec3 lightDirection) {
  vec4 lightSpacePosition = uLightSpaceMatrix * vec4(vWorldPosition, 1.0);
  vec3 projected = lightSpacePosition.xyz / lightSpacePosition.w;
  projected = projected * 0.5 + 0.5;

  if (projected.x < 0.0 || projected.x > 1.0 || projected.y < 0.0 ||
      projected.y > 1.0 || projected.z > 1.0)
    return 1.0;

  float bias = max(0.0015 * (1.0 - dot(normal, lightDirection)), 0.0004);
  vec2 texelSize = 1.0 / vec2(textureSize(uShadowMap, 0));
  float shadow = 0.0;

  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      float depth =
        texture(uShadowMap, projected.xy + vec2(x, y) * texelSize).r;
      if (projected.z - bias > depth)
        shadow += 1.0;
    }
  }

  return 1.0 - shadow / 9.0;
}

void main() {
  vec3 albedo = uBaseColor.rgb;
  float textureAlpha = 1.0;
  if (uFlags.x != 0) {
    vec2 uv = vUV;
    if (uFlags.y != 0)
      uv.y = 1.0 - uv.y;

    vec4 sampled = texture(uBaseColorTexture, uv);
    if (uFlags.z != 0)
      sampled.rgb = pow(sampled.rgb, vec3(2.2));

    albedo *= sampled.rgb;
    textureAlpha = sampled.a;
  }

  vec3 N = normalize(vNormal);
  vec3 V = normalize(uCameraPosition.xyz - vWorldPosition);
  vec3 color = albedo * uAmbientColor.rgb;
  int lightCount = int(uParams.x);
  int shadowLightIndex = int(uParams.z);

  for (int i = 0; i < MAX_DIRECTIONAL_LIGHTS; i++) {
    if (i >= lightCount)
      break;

    vec3 L = normalize(-uLightDirections[i].xyz);
    float ndl = max(dot(N, L), 0.0);

    vec3 H = normalize(L + V);
    float specular = pow(max(dot(N, H), 0.0), 32.0) * 0.25 * ndl;

    float shadow = 1.0;
    if (int(uParams.y) != 0 && i == shadowLightIndex)
      shadow = computeShadow(N, L);

    color += (albedo * ndl + vec3(specular)) * uLightColors[i].xyz * shadow;
  }

  FragColor = vec4(color, uBaseColor.a * textureAlpha);
}
