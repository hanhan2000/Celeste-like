#version 330 core

in vec2 vUV;

uniform sampler2D uScene;
uniform sampler2D uLight;
uniform sampler2D uShadow;

layout(std140) uniform PushConstants {
  vec4 uParams;
};

out vec4 FragColor;

void main() {
  vec2 texel = vec2(uParams.y, uParams.z);
  vec4 light = vec4(0.0);

  for (int y = -1; y <= 1; y++) {
    for (int x = -1; x <= 1; x++) {
      float weight = (x == 0 ? 2.0 : 1.0) * (y == 0 ? 2.0 : 1.0);
      vec2 uv = vUV + vec2(float(x), float(y)) * texel;
      vec4 sample = texture(uLight, uv);
      float shadow = clamp(texture(uShadow, uv).r, 0.0, 1.0);
      light += vec4(sample.rgb * sample.a, sample.a) * shadow * weight;
    }
  }
  light /= 16.0;

  vec4 scene = texture(uScene, vUV);
  float coverage = scene.a;

  if (uParams.x < 0.5)
    scene.rgb += light.rgb * coverage;
  else if (uParams.x < 1.5)
    scene.rgb -= light.rgb * coverage;
  else
    scene.rgb = mix(scene.rgb, light.rgb / max(light.a, 0.0001) * coverage,
                    clamp(light.a, 0.0, 1.0) * coverage);

  FragColor = scene;
}
