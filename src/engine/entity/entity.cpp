#include "entity.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"

Entity2D::~Entity2D() = default;

float Entity2D::getX() const { return this->transform.getPosition().getX(); }

void Entity2D::setX(float x) { this->transform.setPosition({x, this->getY()}); }

float Entity2D::getY() const { return this->transform.getPosition().getY(); }

void Entity2D::setY(float y) { this->transform.setPosition({this->getX(), y}); }

void Entity2D::update(float) {}

Transform2D &Entity2D::getTransform() { return this->transform; }

const Transform2D &Entity2D::getTransform() const { return this->transform; }

PhysicsEntity2D::PhysicsEntity2D() {
  this->body = std::make_unique<Body2D>();
  this->body->attachTransform(&this->transform);

  this->attribute = std::make_unique<SimpleAttribute>();
}

Attribute &PhysicsEntity2D::getAttribute() { return *this->attribute; }

const Attribute &PhysicsEntity2D::getAttribute() const {
  return *this->attribute;
}

float PhysicsEntity2D::getX() const { return this->body->getPosition().getX(); }

void PhysicsEntity2D::setX(float x) {
  this->body->setPosition({x, this->getY()});
}

float PhysicsEntity2D::getY() const { return this->body->getPosition().getY(); }

void PhysicsEntity2D::setY(float y) {
  this->body->setPosition({this->getX(), y});
}

Body2D *PhysicsEntity2D::getBody() { return this->body.get(); }
