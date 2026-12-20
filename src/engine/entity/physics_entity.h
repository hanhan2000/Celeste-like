#pragma once

#include "engine/entity/entity2d.h"

#include <memory>

namespace celeste::physics {
class Body2D;
}

namespace celeste::entity {

class PhysicsEntity2D : public Entity2D {
protected:
  std::unique_ptr<physics::Body2D> body;

public:
  PhysicsEntity2D();
  ~PhysicsEntity2D() override;

  PhysicsEntity2D(const PhysicsEntity2D &) = delete;
  PhysicsEntity2D &operator=(const PhysicsEntity2D &) = delete;

  float getX() const override;
  void setX(float x) override;

  float getY() const override;
  void setY(float y) override;

  physics::Body2D *getBody();
  const physics::Body2D *getBody() const;
};

} // namespace celeste::entity
