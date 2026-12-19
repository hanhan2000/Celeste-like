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

class CharacterController3D;

class PhysicsWorld3D {
private:
  struct ColliderRef {
    Body3D *body = nullptr;
    Collider3D *collider = nullptr;
    AABB3D bounds;
  };

  Vec3 gravity{0.0f, 900.0f, 0.0f};

  std::vector<Body3D *> bodies;
  std::vector<CharacterController3D *> controllers;
  std::vector<PhysicsListener3D *> listeners;
  std::vector<ColliderRef> colliderRefs;

  CollisionDispatcher3D dispatcher;
  SpatialHash3D broadphase;
  bool broadphaseDirty = true;

  std::vector<Contact3D> contacts;
  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact3D>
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
  contactKey(const Contact3D &contact);

public:
  PhysicsWorld3D() = default;

  PhysicsWorld3D(const PhysicsWorld3D &) = delete;
  PhysicsWorld3D &operator=(const PhysicsWorld3D &) = delete;

  void markDirty() { this->broadphaseDirty = true; }

  void setGravity(const Vec3 &gravity) { this->gravity = gravity; }
  const Vec3 &getGravity() const { return this->gravity; }

  void step(float dt);

  void addBody(Body3D *body);
  void removeBody(Body3D *body);

  void addController(CharacterController3D *controller);
  void removeController(CharacterController3D *controller);

  void addListener(PhysicsListener3D *listener);
  void removeListener(PhysicsListener3D *listener);

  CollisionDispatcher3D &getDispatcher() { return this->dispatcher; }
  const CollisionDispatcher3D &getDispatcher() const {
    return this->dispatcher;
  }

  bool isBlocked(const Body3D &body, const Vec3 &direction,
                 const QueryFilter3D &filter = {});

  bool sweepBody(const Body3D &body, const Vec3 &motion,
                 ShapeCastHit3D &hit, const QueryFilter3D &filter = {});

  bool sweep(const Shape3D &shape, const Transform3D &transform,
             const Vec3 &motion, ShapeCastHit3D &hit,
             const QueryFilter3D &filter = {});

  bool raycast(const Vec3 &origin, const Vec3 &direction, float maxDistance,
               RaycastHit3D &hit, const QueryFilter3D &filter = {});

  std::vector<OverlapResult3D>
  overlap(const Shape3D &shape, const Transform3D &transform,
          const QueryFilter3D &filter = {});

  bool isSolidAt(const Vec3 &point, const QueryFilter3D &filter = {});

  const std::vector<Contact3D> &getContacts() const { return this->contacts; }
};
