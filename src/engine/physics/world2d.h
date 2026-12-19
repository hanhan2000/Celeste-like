#pragma once

#include "engine/physics/body2d.h"
#include "engine/physics/broadphase.h"
#include "engine/physics/collision2d.h"
#include "engine/physics/listeners.h"
#include "engine/physics/queries.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

class CharacterController2D;

class PhysicsWorld2D {
private:
  struct ColliderRef {
    Body2D *body = nullptr;
    Collider2D *collider = nullptr;
    AABB2D bounds;
  };

  Vec2 gravity{0.0f, 900.0f};

  std::vector<Body2D *> bodies;
  std::vector<CharacterController2D *> controllers;
  std::vector<PhysicsListener2D *> listeners;
  std::vector<ColliderRef> colliderRefs;

  CollisionDispatcher2D dispatcher;
  SpatialHash2D broadphase;
  bool broadphaseDirty = true;

  std::vector<Contact2D> contacts;
  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact2D>
      activeContacts;

  void refreshBroadphase();
  void beginStep();
  void stepCharacters(float dt);
  void integrateVelocities(float dt);
  void moveKinematicBodies(float dt);
  void generateContacts();
  void solveContacts(float dt);
  void integratePositions(float dt);
  void correctPositions();
  void emitEvents();

  static std::pair<std::uintptr_t, std::uintptr_t>
  contactKey(const Contact2D &contact);

public:
  PhysicsWorld2D() = default;

  PhysicsWorld2D(const PhysicsWorld2D &) = delete;
  PhysicsWorld2D &operator=(const PhysicsWorld2D &) = delete;

  void markDirty() { this->broadphaseDirty = true; }

  void setGravity(const Vec2 &gravity) { this->gravity = gravity; }
  const Vec2 &getGravity() const { return this->gravity; }

  void step(float dt);

  void addBody(Body2D *body);
  void removeBody(Body2D *body);

  void addController(CharacterController2D *controller);
  void removeController(CharacterController2D *controller);

  void addListener(PhysicsListener2D *listener);
  void removeListener(PhysicsListener2D *listener);

  CollisionDispatcher2D &getDispatcher() { return this->dispatcher; }
  const CollisionDispatcher2D &getDispatcher() const {
    return this->dispatcher;
  }

  bool isBlocked(const Body2D &body, const Vec2 &direction,
                 const QueryFilter2D &filter = {});

  bool sweepBody(const Body2D &body, const Vec2 &motion,
                 ShapeCastHit2D &hit, const QueryFilter2D &filter = {});

  bool sweep(const Shape2D &shape, const Transform2D &transform,
             const Vec2 &motion, ShapeCastHit2D &hit,
             const QueryFilter2D &filter = {});

  bool raycast(const Vec2 &origin, const Vec2 &direction, float maxDistance,
               RaycastHit2D &hit, const QueryFilter2D &filter = {});

  std::vector<OverlapResult2D>
  overlap(const Shape2D &shape, const Transform2D &transform,
          const QueryFilter2D &filter = {});

  bool isSolidAt(const Vec2 &point, const QueryFilter2D &filter = {});

  const std::vector<Contact2D> &getContacts() const { return this->contacts; }
};
