#pragma once

#include "engine/math/vec.h"
#include "engine/render/color.h"

#include <span>
#include <utility>
#include <vector>

namespace celeste::render {

class CanvasSpace;

inline constexpr int MAX_POINT_LIGHTS_2D = 64;

enum class LightBlendMode {
  Add,
  Subtract,
  Mix,
};

enum class LightShadowMode {
  Hard,
  Soft,
};

struct PointLight2DData {
  math::Vec2 position{};
  Color color{Color::WHITE};
  float intensity = 1.0f;
  float startRadius = 0.0f;
  float endRadius = 0.0f;
  LightBlendMode blendMode = LightBlendMode::Add;
  bool castShadows = false;
  LightShadowMode shadowMode = LightShadowMode::Hard;
};

struct LightOccluderEdge {
  math::Vec2 a{};
  math::Vec2 b{};
};

struct RenderLighting2D {
  float darkness = 0.0f;
  std::vector<PointLight2DData> lights;
  std::vector<LightOccluderEdge> occluderEdges;
};

class PointLight2D {
private:
  CanvasSpace *space = nullptr;

  math::Vec2 position{};
  Color color{Color::WHITE};
  float intensity = 1.0f;
  float startRadius = 0.0f;
  float endRadius = 0.0f;
  LightBlendMode blendMode = LightBlendMode::Add;
  bool castShadows = false;
  LightShadowMode shadowMode = LightShadowMode::Hard;
  bool visible = true;

public:
  PointLight2D() = default;
  ~PointLight2D();

  PointLight2D(const PointLight2D &) = delete;
  PointLight2D &operator=(const PointLight2D &) = delete;

  void attach(CanvasSpace &space);
  void detach();

  void setPosition(const math::Vec2 &position) { this->position = position; }
  const math::Vec2 &getPosition() const { return this->position; }

  void setColor(const Color &color) { this->color = color; }
  const Color &getColor() const { return this->color; }

  void setIntensity(float intensity) { this->intensity = intensity; }
  float getIntensity() const { return this->intensity; }

  void setStartRadius(float radius) { this->startRadius = radius; }
  float getStartRadius() const { return this->startRadius; }

  void setEndRadius(float radius) { this->endRadius = radius; }
  float getEndRadius() const { return this->endRadius; }

  void setBlendMode(LightBlendMode blendMode) { this->blendMode = blendMode; }
  LightBlendMode getBlendMode() const { return this->blendMode; }

  void setCastShadows(bool castShadows) { this->castShadows = castShadows; }
  bool castsShadows() const { return this->castShadows; }

  void setShadowMode(LightShadowMode shadowMode) {
    this->shadowMode = shadowMode;
  }
  LightShadowMode getShadowMode() const { return this->shadowMode; }

  void setVisible(bool visible) { this->visible = visible; }
  bool isVisible() const { return this->visible; }
};

class LightOccluder2D {
private:
  CanvasSpace *space = nullptr;
  std::vector<LightOccluderEdge> edges;
  bool visible = true;

public:
  LightOccluder2D() = default;
  ~LightOccluder2D();

  LightOccluder2D(const LightOccluder2D &) = delete;
  LightOccluder2D &operator=(const LightOccluder2D &) = delete;

  void attach(CanvasSpace &space);
  void detach();

  void setEdges(std::vector<LightOccluderEdge> edges) {
    this->edges = std::move(edges);
  }
  const std::vector<LightOccluderEdge> &getEdges() const {
    return this->edges;
  }

  void addEdge(const math::Vec2 &a, const math::Vec2 &b) {
    this->edges.push_back({a, b});
  }
  void addPolygon(std::span<const math::Vec2> points);

  void setVisible(bool visible) { this->visible = visible; }
  bool isVisible() const { return this->visible; }
};

}
