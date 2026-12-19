#pragma once

#include "engine/math/vec.h"

class Body2D;
class Collider2D;
class Body3D;
class Collider3D;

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

  Vec2 normal;
  Vec2 point;
  float penetration = 0.0f;
  float friction = 0.5f;
  float restitution = 0.0f;
  bool sensor = false;
};

struct Contact3D {
  Body3D *a = nullptr;
  Body3D *b = nullptr;
  Collider3D *ca = nullptr;
  Collider3D *cb = nullptr;

  Vec3 normal;
  Vec3 point;
  float penetration = 0.0f;
  float friction = 0.5f;
  float restitution = 0.0f;
  bool sensor = false;
};

class PhysicsListener2D {
public:
  virtual ~PhysicsListener2D() = default;

  virtual void onContact(ContactPhase phase, const Contact2D &contact) {}
  virtual void onTrigger(ContactPhase phase, const Contact2D &contact) {}
};

class PhysicsListener3D {
public:
  virtual ~PhysicsListener3D() = default;

  virtual void onContact(ContactPhase phase, const Contact3D &contact) {}
  virtual void onTrigger(ContactPhase phase, const Contact3D &contact) {}
};
