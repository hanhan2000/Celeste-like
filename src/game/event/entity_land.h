#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

namespace celeste::entity {
class Entity2D;
}

namespace celeste::game {

class EntityLandEvent : public event::Event {
private:
  entity::Entity2D *entity = nullptr;
  math::Vec2 foot;
  float speed = 0.0f;

public:
  EntityLandEvent(entity::Entity2D &source, const math::Vec2 &foot, float speed)
      : entity(&source), foot(foot), speed(speed) {}

  entity::Entity2D &getEntity() const { return *this->entity; }
  const math::Vec2 &getFoot() const { return this->foot; }
  float getSpeed() const { return this->speed; }
};

} // namespace celeste::game
