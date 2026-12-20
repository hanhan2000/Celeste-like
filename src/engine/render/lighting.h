#pragma once

#include "engine/math/vec.h"

#include <array>

namespace celeste::render {

class RenderSpace;

inline constexpr int MAX_DIRECTIONAL_LIGHTS = 4;

struct DirectionalLightData {
  math::Vec3 direction{0.0f, -1.0f, 0.0f};
  math::Vec3 color{1.0f, 1.0f, 1.0f};
  bool castShadow = false;
};

struct RenderLighting {
  math::Vec3 ambient{0.25f, 0.25f, 0.3f};
  std::array<DirectionalLightData, MAX_DIRECTIONAL_LIGHTS> directionalLights{};
  int directionalLightCount = 0;
  int shadowLightIndex = -1;
};

class DirectionalLight {
private:
  RenderSpace *space = nullptr;

  math::Vec3 direction{0.0f, -1.0f, 0.0f};
  math::Vec3 color{1.0f, 1.0f, 1.0f};
  float intensity = 1.0f;
  bool castShadow = false;

public:
  DirectionalLight() = default;
  ~DirectionalLight();

  DirectionalLight(const DirectionalLight &) = delete;
  DirectionalLight &operator=(const DirectionalLight &) = delete;

  void attach(RenderSpace &space);
  void detach();

  void setDirection(const math::Vec3 &direction) {
    this->direction = direction;
  }
  void setColor(const math::Vec3 &color) { this->color = color; }
  void setIntensity(float intensity) { this->intensity = intensity; }
  void setCastShadow(bool castShadow) { this->castShadow = castShadow; }

  const math::Vec3 &getDirection() const { return this->direction; }
  const math::Vec3 &getColor() const { return this->color; }
  float getIntensity() const { return this->intensity; }
  bool castsShadow() const { return this->castShadow; }
};

} // namespace celeste::render
