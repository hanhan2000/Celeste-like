#pragma once

#include "engine/physics/world2d.h"
#include "engine/physics/world3d.h"

namespace celeste::physics {

class PhysicsSpace {
private:
  PhysicsWorld2D world2D;
  PhysicsWorld3D world3D;

public:
  void step(float dt) {
    this->world2D.step(dt);
    this->world3D.step(dt);
  }

  PhysicsWorld2D &getWorld2D() { return this->world2D; }
  const PhysicsWorld2D &getWorld2D() const { return this->world2D; }

  PhysicsWorld3D &getWorld3D() { return this->world3D; }
  const PhysicsWorld3D &getWorld3D() const { return this->world3D; }
};

} // namespace celeste::physics
