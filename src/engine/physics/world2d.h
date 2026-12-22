#pragma once

#include "engine/physics/body2d.h"
#include "engine/physics/broadphase.h"
#include "engine/physics/listeners.h"
#include "engine/physics/queries.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace celeste::physics {

class CharacterController2D;
class ContactModifier2D;

class PhysicsWorld2D {
private:
  friend class Body2D;
  friend class CharacterController2D;

  struct ColliderRef {
    Body2D *body = nullptr;
    Collider2D *collider = nullptr;
    AABB2D bounds;
  };

  math::Vec2 gravity{0.0f, 900.0f};

  std::vector<Body2D *> bodies;
  std::vector<CharacterController2D *> controllers;
  std::vector<PhysicsListener2D *> listeners;
  std::vector<ContactModifier2D *> contactModifiers;
  mutable std::vector<ColliderRef> colliderRefs;

  mutable SpatialHash2D broadphase;
  mutable bool broadphaseDirty = true;

  std::vector<Contact2D> contacts;
  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact2D> activeContacts;

  void refreshBroadphase() const;
  void markDirty() { this->broadphaseDirty = true; }

  void addBody(Body2D *body);
  void removeBody(Body2D *body);

  void addController(CharacterController2D *controller);
  void removeController(CharacterController2D *controller);

  void modifyContacts(float dt);

  void excludeSupportedBodies(const Body2D &support,
                              QueryFilter2D &filter) const;

  bool tryPushBody(Body2D &body, const math::Vec2 &displacement,
                   math::Vec2 &blocked);

public:
  PhysicsWorld2D() = default;
  ~PhysicsWorld2D();

  PhysicsWorld2D(const PhysicsWorld2D &) = delete;
  PhysicsWorld2D &operator=(const PhysicsWorld2D &) = delete;

  void setGravity(const math::Vec2 &gravity) { this->gravity = gravity; }
  const math::Vec2 &getGravity() const { return this->gravity; }

  void step(float dt);

  void addListener(PhysicsListener2D *listener);
  void removeListener(PhysicsListener2D *listener);

  void addContactModifier(ContactModifier2D &modifier);
  void removeContactModifier(ContactModifier2D &modifier);

  bool sweepBody(const Body2D &body, const math::Vec2 &motion,
                 ShapeCastHit2D &hit, const QueryFilter2D &filter = {}) const;

  bool sweep(const Shape2D &shape, const core::Transform2D &transform,
             const math::Vec2 &motion, ShapeCastHit2D &hit,
             const QueryFilter2D &filter = {}) const;

  bool raycast(const math::Vec2 &origin, const math::Vec2 &direction,
               float maxDistance, RaycastHit2D &hit,
               const QueryFilter2D &filter = {}) const;

  std::vector<OverlapResult2D> overlap(const Shape2D &shape,
                                       const core::Transform2D &transform,
                                       const QueryFilter2D &filter = {}) const;

  bool isSolidAt(const math::Vec2 &point,
                 const QueryFilter2D &filter = {}) const;

  const std::vector<Contact2D> &getContacts() const { return this->contacts; }
};

} // namespace celeste::physics
