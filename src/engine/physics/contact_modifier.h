#pragma once

namespace celeste::physics {

struct Contact2D;
class PhysicsWorld2D;

struct ContactModificationContext2D {
  PhysicsWorld2D *world = nullptr;
  float dt = 0.0f;
};

class ContactModifier2D {
public:
  virtual ~ContactModifier2D() = default;

  virtual void modifyContact(Contact2D &contact,
                             const ContactModificationContext2D &context) = 0;
};

} // namespace celeste::physics
