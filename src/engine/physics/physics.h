#pragma once

#include "engine/physics/body.h"
#include "engine/physics/terrian.h"
#include <vector>

class Physics {
public:
  virtual ~Physics() = default;

  virtual void step(float dt) = 0;
};

class Physics2D : public Physics {
private:
  std::vector<Body2D *> bodies;

  std::vector<Contact2D> contacts;

  const Terrian2D *terrian = nullptr;

  Vec2 gravity{0.0f, 900.0f};

  void clearFlag(float dt);

  void integrate(float dt);

  void moveBodies(float dt);

  void detectePairs();

  bool collidesAt(const Body2D &body, const Vec2 &position) const;

public:
  void addBody(Body2D *body);
  void removeBody(Body2D *body);

  void step(float dt) override;

  bool overlaps(const Body2D &a, const Body2D &b);

  void setTerrian(const Terrian2D *terrian);

  const std::vector<Contact2D> &getContacts() const;

  void present(float alpha);
};

class Physics3D : public Physics {
public:
  void step(float dt) override {};
};
