#pragma once

#include "engine/math/vec.h"
#include "engine/physics/body2d.h"
#include "engine/render/texture.h"

#include <random>
#include <vector>

namespace celeste::physics {
class PhysicsWorld2D;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class OneWayPlatformInteraction2D;
class TextureAtlas;

class BridgeTile {
private:
  enum class State { Idle, Shaking, Falling, Gone };

  struct Part {
    render::Subtexture frame;
    float top = 0.0f;
    float rotation = 0.0f;
    float fallOffsetY = 0.0f;
    bool rotating = false;
  };

  physics::Body2D body;
  math::Vec2 position;
  float width = 0.0f;
  float fallLimitY = 0.0f;

  State state = State::Idle;
  float shakeTimer = 0.0f;
  float shakeIntervalTimer = 0.0f;
  math::Vec2 shakeOffset;
  float speedY = 0.0f;
  float colorLerp = 0.0f;

  std::vector<Part> parts;

public:
  BridgeTile(const math::Vec2 &position, float width, float sourceX,
             const TextureAtlas &atlas, OneWayPlatformInteraction2D &oneWay,
             float fallLimitY);

  void attach(physics::PhysicsWorld2D &world);
  void detach();

  void fall(float delay);

  bool update(float dt, std::mt19937 &random);

  bool isSupport() const { return this->width == 16.0f; }

  bool isDeckAt(const math::Vec2 &point) const;

  const math::Vec2 &getPosition() const { return this->position; }

  void draw(render::Canvas2D &canvas, int depth) const;
};

} // namespace celeste::game
