#pragma once

#include "engine/physics/body3d.h"
#include "engine/physics/broadphase.h"
#include "engine/physics/collision3d.h"
#include "engine/physics/listeners.h"
#include "engine/physics/queries.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace celeste::physics {

class CharacterController3D;

class PhysicsWorld3D {
private:
  friend class Body3D;
  friend class CharacterController3D;

  struct ColliderRef {
    Body3D *body = nullptr;
    Collider3D *collider = nullptr;
    AABB3D bounds;
  };

  math::Vec3 gravity{0.0f, 900.0f, 0.0f};

  std::vector<Body3D *> bodies;
  std::vector<CharacterController3D *> controllers;
  std::vector<PhysicsListener3D *> listeners;
  mutable std::vector<ColliderRef> colliderRefs;

  mutable SpatialHash3D broadphase;
  mutable bool broadphaseDirty = true;

  std::vector<Contact3D> contacts;
  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact3D> activeContacts;

  void refreshBroadphase() const;
  void markDirty() { this->broadphaseDirty = true; }

  void addBody(Body3D *body);
  void removeBody(Body3D *body);

  void addController(CharacterController3D *controller);
  void removeController(CharacterController3D *controller);

public:
  PhysicsWorld3D() = default;
  ~PhysicsWorld3D();

  PhysicsWorld3D(const PhysicsWorld3D &) = delete;
  PhysicsWorld3D &operator=(const PhysicsWorld3D &) = delete;

  void setGravity(const math::Vec3 &gravity) { this->gravity = gravity; }
  const math::Vec3 &getGravity() const { return this->gravity; }

  void step(float dt);

  void addListener(PhysicsListener3D *listener);
  void removeListener(PhysicsListener3D *listener);

  bool sweepBody(const Body3D &body, const math::Vec3 &motion, ShapeCastHit3D &hit,
                 const QueryFilter3D &filter = {}) const;

  bool sweep(const Shape3D &shape, const core::Transform3D &transform,
             const math::Vec3 &motion, ShapeCastHit3D &hit,
             const QueryFilter3D &filter = {}) const;

  bool raycast(const math::Vec3 &origin, const math::Vec3 &direction, float maxDistance,
               RaycastHit3D &hit, const QueryFilter3D &filter = {}) const;

  std::vector<OverlapResult3D> overlap(const Shape3D &shape,
                                       const core::Transform3D &transform,
                                       const QueryFilter3D &filter = {}) const;

  bool isSolidAt(const math::Vec3 &point, const QueryFilter3D &filter = {}) const;

  const std::vector<Contact3D> &getContacts() const { return this->contacts; }
};

} // namespace celeste::physics
