#include "entity.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"

Attribute &SimpleEntity2D::getAttribute() { return *this->attribute.get(); }

const Attribute &SimpleEntity2D::getAttribute() const {
  return *this->attribute.get();
}

float SimpleEntity2D::getX() const { return this->body->getPosition().getX(); }

void SimpleEntity2D::setX(float x) {
  this->body->setPosition({x, this->getY()});
}

float SimpleEntity2D::getY() const { return this->body->getPosition().getY(); }

void SimpleEntity2D::setY(float y) {
  this->body->setPosition({this->getX(), y});
}

Body2D *SimpleEntity2D::getBody() { return this->body; }
