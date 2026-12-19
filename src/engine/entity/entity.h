#pragma once

#include "engine/core/transform.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/render/paint.h"

#include <memory>

class Scene;

class Entity2D {
private:
  Scene *scene = nullptr;

protected:
  Transform2D transform;

public:
  virtual ~Entity2D();

  virtual void onAttach() {}

  virtual float getX() const;
  virtual void setX(float x);

  virtual float getY() const;
  virtual void setY(float y);

  virtual void update(float dt);

  virtual void draw(Paint &paint) = 0;

  Transform2D &getTransform();

  const Transform2D &getTransform() const;

  Scene *getScene() const { return this->scene; }

private:
  friend class Scene;
};

class PhysicsEntity2D : public Entity2D {
protected:
  std::unique_ptr<Body2D> body;

  std::unique_ptr<Attribute> attribute;

public:
  PhysicsEntity2D();

  virtual Attribute &getAttribute();
  virtual const Attribute &getAttribute() const;

  float getX() const override;
  void setX(float x) override;

  float getY() const override;
  void setY(float y) override;

  Body2D *getBody();
};

class Entity3D {};
