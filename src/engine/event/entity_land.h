#pragma once

#include "engine/event/event.h"
#include "engine/physics/vec.h"

class Entity2D;

class EntityLandEvent : public Event {
private:
  Entity2D *entity = nullptr;
  Vec2 foot;
  float speed = 0.0f;

public:
  EntityLandEvent(Entity2D &source, const Vec2 &foot, float speed)
      : entity(&source), foot(foot), speed(speed) {}

  Entity2D &getEntity() const { return *this->entity; }
  const Vec2 &getFoot() const { return this->foot; }
  float getSpeed() const { return this->speed; }
};
