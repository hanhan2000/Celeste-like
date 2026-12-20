#pragma once

namespace celeste::physics {

class Body2D;
class PhysicsWorld2D;

class CustomPhysicsCallback2D {
public:
  virtual ~CustomPhysicsCallback2D() = default;

  virtual void applyCustomPhysics(PhysicsWorld2D &world, Body2D &body,
                                  float dt) = 0;
};

} // namespace celeste::physics
