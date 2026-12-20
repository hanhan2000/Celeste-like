#pragma once

#include "engine/math/vec.h"

namespace celeste::physics {

class Body2D;
class Collider2D;
class Body3D;
class Collider3D;
class PhysicsWorld2D;
class PhysicsWorld3D;

enum class ContactPhase {
  Begin,
  Stay,
  End,
};

struct Contact2D {
  Body2D *a = nullptr;
  Body2D *b = nullptr;
  Collider2D *ca = nullptr;
  Collider2D *cb = nullptr;

  math::Vec2 normal;
  math::Vec2 point;
  float penetration = 0.0f;
  float friction = 0.5f;
  float restitution = 0.0f;
  bool sensor = false;
  bool enabled = true;
};

struct Contact3D {
  Body3D *a = nullptr;
  Body3D *b = nullptr;
  Collider3D *ca = nullptr;
  Collider3D *cb = nullptr;

  math::Vec3 normal;
  math::Vec3 point;
  float penetration = 0.0f;
  float friction = 0.5f;
  float restitution = 0.0f;
  bool sensor = false;
};

class PhysicsListener2D {
  friend class PhysicsWorld2D;

private:
  PhysicsWorld2D *world = nullptr;

public:
  virtual ~PhysicsListener2D();

  virtual void onContact(ContactPhase phase, const Contact2D &contact) {}
  virtual void onTrigger(ContactPhase phase, const Contact2D &contact) {}
};

class PhysicsListener3D {
  friend class PhysicsWorld3D;

private:
  PhysicsWorld3D *world = nullptr;

public:
  virtual ~PhysicsListener3D();

  virtual void onContact(ContactPhase phase, const Contact3D &contact) {}
  virtual void onTrigger(ContactPhase phase, const Contact3D &contact) {}
};

} // namespace celeste::physics
