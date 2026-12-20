#pragma once

#include "engine/core/transform.h"
#include "engine/entity/entity.h"
#include "engine/render/canvas_item.h"

namespace celeste::entity {

class Entity2D : public Entity, public render::CanvasItem {
private:
  void bind(scene::Scene &scene) override;

protected:
  core::Transform2D transform;

public:
  virtual ~Entity2D();

  virtual float getX() const;
  virtual void setX(float x);

  virtual float getY() const;
  virtual void setY(float y);

  virtual void update(float dt);

  void draw(render::Canvas2D &canvas) override = 0;

  core::Transform2D &getTransform();

  const core::Transform2D &getTransform() const;
};

} // namespace celeste::entity
