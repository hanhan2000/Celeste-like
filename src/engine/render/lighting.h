#pragma once

#include "engine/math/vec.h"

class RenderSpace;

struct RenderLighting {
  Vec3 ambient{0.25f, 0.25f, 0.3f};
  Vec3 lightDirection{0.0f, -1.0f, 0.0f};
  Vec3 lightColor{1.0f, 1.0f, 1.0f};
  bool hasDirectional = false;
  bool castShadow = false;
};

class DirectionalLight {
private:
  RenderSpace *space = nullptr;

  Vec3 direction{0.0f, -1.0f, 0.0f};
  Vec3 color{1.0f, 1.0f, 1.0f};
  float intensity = 1.0f;
  bool castShadow = false;

public:
  DirectionalLight() = default;
  ~DirectionalLight();

  DirectionalLight(const DirectionalLight &) = delete;
  DirectionalLight &operator=(const DirectionalLight &) = delete;

  void attach(RenderSpace &space);
  void detach();

  void setDirection(const Vec3 &direction) { this->direction = direction; }
  void setColor(const Vec3 &color) { this->color = color; }
  void setIntensity(float intensity) { this->intensity = intensity; }
  void setCastShadow(bool castShadow) { this->castShadow = castShadow; }

  const Vec3 &getDirection() const { return this->direction; }
  const Vec3 &getColor() const { return this->color; }
  float getIntensity() const { return this->intensity; }
  bool castsShadow() const { return this->castShadow; }
};
