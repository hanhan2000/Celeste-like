#pragma once

#include "engine/asset/texture.h"
#include "engine/entity/physics_entity.h"
#include "engine/math/vec.h"
#include "game/physics/one_way_platform_interaction.h"

namespace celeste::physics {
class PhysicsWorld2D;
}

namespace celeste::game {

class Level;

class Car : public entity::PhysicsEntity2D {
private:
  Level *level = nullptr;
  physics::PhysicsWorld2D *world = nullptr;

  OneWayPlatformInteraction2D oneWay;

  asset::Subtexture bodyFrame;
  asset::Subtexture wheelsFrame;
  asset::Subtexture barrierFrame;

  math::Vec2 anchor;
  int dipPixels = 0;
  float recovery = 0.0f;
  bool hadRider = false;

public:
  Car(const math::Vec2 &position, Level &level);

  void onAttach() override;
  void update(float dt) override;

  void activate(physics::PhysicsWorld2D &world);
  void deactivate();

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
