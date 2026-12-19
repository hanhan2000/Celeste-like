#pragma once

#include "engine/physics/body.h"
#include "engine/physics/sweep.h"
#include "engine/service/service.h"

#include <cstdint>
#include <vector>

struct RectShape2D {
  Vec2 topLeft;
  Vec2 size;
};

class Physics {
public:
  virtual ~Physics() = default;

  virtual void step(float dt) = 0;
};

class Physics2D : public Physics, public Service {
public:
  using StaticBodyHandle = std::uint64_t;

private:
  struct StaticBody {
    StaticBodyHandle handle = 0;
    std::vector<RectShape2D> shapes;
  };

  std::vector<Body2D *> bodies;

  std::vector<Contact2D> contacts;

  std::vector<StaticBody> staticBodies;

  StaticBodyHandle nextStaticBodyHandle = 1;

  Vec2 gravity{0.0f, 900.0f};

  void clearFlag(float dt);

  void integrate(float dt);

  void moveBodies(float dt);

  void detectGround();

  void detectePairs();

  SweepHit2D sweepBody(const Body2D &body, const Vec2 &motion) const;

public:
  void shutdown() override;

  void addBody(Body2D *body);
  void removeBody(Body2D *body);

  StaticBodyHandle createStaticBody(std::vector<RectShape2D> shapes);
  void destroyStaticBody(StaticBodyHandle handle);

  void step(float dt) override;

  bool overlaps(const Body2D &a, const Body2D &b);

  bool isBlocked(const Body2D &body, const Vec2 &direction) const;

  bool isSolidAt(const Vec2 &point) const;

  const std::vector<Contact2D> &getContacts() const;
};

class Physics3D : public Physics {
public:
  void step(float dt) override {};
};
