#include "engine/physics/listeners.h"

#include "engine/physics/world2d.h"
#include "engine/physics/world3d.h"

namespace celeste::physics {

PhysicsListener2D::~PhysicsListener2D() {
  if (this->world != nullptr)
    this->world->removeListener(this);
}

PhysicsListener3D::~PhysicsListener3D() {
  if (this->world != nullptr)
    this->world->removeListener(this);
}

} // namespace celeste::physics
