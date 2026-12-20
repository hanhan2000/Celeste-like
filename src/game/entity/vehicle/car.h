#pragma once

#include "engine/asset/texture.h"
#include "engine/entity/entity2d.h"
#include "engine/math/vec.h"
#include "engine/physics/body2d.h"

namespace celeste::physics {
class Collider2D;
class PhysicsWorld2D;
}

namespace celeste::game {

class Level;
class Player;

class Car : public entity::Entity2D {
private:
  Level *level = nullptr;

  physics::Body2D roofBody;
  physics::Body2D hoodBody;

  physics::Collider2D *roofCollider = nullptr;
  physics::Collider2D *hoodCollider = nullptr;

  asset::Subtexture bodyFrame;
  asset::Subtexture wheelsFrame;
  asset::Subtexture barrierFrame;

public:
  Car(const math::Vec2 &position, Level &level);

  void onAttach() override;

  void activate(physics::PhysicsWorld2D &world);
  void deactivate();

  void updateOneWay(const Player &player);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
