#pragma once

#include "engine/core/transform.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/render/paint.h"

#include <memory>

class Entity2D {
protected:
  Transform2D transform;

  std::unique_ptr<Attribute> attribute;

public:
  virtual ~Entity2D() = default;

  virtual Attribute &getAttribute() = 0;
  virtual const Attribute &getAttribute() const = 0;

  virtual float getX() const = 0;
  virtual void setX(float x) = 0;

  virtual float getY() const = 0;
  virtual void setY(float y) = 0;

  virtual Body2D *getBody() = 0;

  virtual void update(float dt) = 0;

  virtual void draw(Paint &paint) = 0;

  Transform2D &getTransform() { return this->transform; }

  const Transform2D &getTransform() const { return this->transform; }
};

class SimpleEntity2D : public Entity2D {
protected:
  Body2D *body = new Body2D();

public:
  SimpleEntity2D() { this->body->attachTransform(&this->transform); }

  Attribute &getAttribute() override;
  const Attribute &getAttribute() const override;

  float getX() const override;
  void setX(float x) override;

  float getY() const override;
  void setY(float y) override;

  Body2D *getBody() override;
};

class Entiity3D {};
