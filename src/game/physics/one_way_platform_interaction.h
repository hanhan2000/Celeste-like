#pragma once

#include "engine/physics/collision_interaction.h"

namespace celeste::game {

class OneWayPlatformInteraction2D : public physics::CollisionInteraction2D {
private:
  // Outward normal of the blocking side; Y grows downward.
  math::Vec2 normal{0.0f, -1.0f};
  float margin = 0.01f;

public:
  explicit OneWayPlatformInteraction2D(
      const math::Vec2 &normal = {0.0f, -1.0f}, float margin = 0.01f);

  void setNormal(const math::Vec2 &normal);
  const math::Vec2 &getNormal() const { return this->normal; }

  void setMargin(float margin);
  float getMargin() const { return this->margin; }

  bool allowSweep(
      const physics::CollisionInteractionContext2D &context) const override;

  bool allowOverlap(
      const physics::CollisionInteractionContext2D &context) const override;

  bool allowPoint(
      const physics::CollisionInteractionContext2D &context) const override;

  bool allowContact(
      const physics::CollisionInteractionContext2D &context) const override;
};

} // namespace celeste::game
