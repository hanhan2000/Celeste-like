#pragma once

#include "engine/render/texture.h"
#include "engine/entity/physics_entity.h"
#include "engine/math/vec.h"
#include "game/physics/one_way_platform_interaction.h"

namespace celeste::physics {
class PhysicsWorld2D;
}

namespace celeste::game {

struct EntityData;
class Level;

class Car : public entity::PhysicsEntity2D {
private:
  physics::PhysicsWorld2D *world = nullptr;

  OneWayPlatformInteraction2D oneWay;

  render::Subtexture bodyFrame;
  render::Subtexture wheelsFrame;
  render::Subtexture barrierFrame;

  math::Vec2 anchor;
  int dipPixels = 0;
  float recovery = 0.0f;
  bool hadRider = false;

public:
  explicit Car(const math::Vec2 &position);

  static void spawn(Level &level, const EntityData &data);

  void onAttach() override;
  void update(float dt) override;

  void activate(physics::PhysicsWorld2D &world);
  void deactivate();

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
