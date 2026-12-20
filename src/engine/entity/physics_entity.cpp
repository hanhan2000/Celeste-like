#include "engine/entity/physics_entity.h"

#include "engine/physics/body2d.h"

namespace celeste::entity {

using namespace celeste::physics;

PhysicsEntity2D::PhysicsEntity2D() : body(std::make_unique<Body2D>()) {}

PhysicsEntity2D::~PhysicsEntity2D() = default;

float PhysicsEntity2D::getX() const { return this->body->getPosition().getX(); }

void PhysicsEntity2D::setX(float x) {
  this->body->setPosition({x, this->getY()});
}

float PhysicsEntity2D::getY() const { return this->body->getPosition().getY(); }

void PhysicsEntity2D::setY(float y) {
  this->body->setPosition({this->getX(), y});
}

Body2D *PhysicsEntity2D::getBody() { return this->body.get(); }

const Body2D *PhysicsEntity2D::getBody() const { return this->body.get(); }

} // namespace celeste::entity
