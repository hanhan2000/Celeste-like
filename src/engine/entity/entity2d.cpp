#include "engine/entity/entity2d.h"

#include "engine/math/vec.h"
#include "engine/scene/scene.h"

namespace celeste::entity {

using namespace celeste::core;

Entity2D::~Entity2D() = default;

void Entity2D::bind(scene::Scene &scene) {
  this->scene = &scene;
  this->attach(scene.getRenderSpace());
  this->onAttach();
}

float Entity2D::getX() const { return this->transform.getPosition().getX(); }

void Entity2D::setX(float x) { this->transform.setPosition({x, this->getY()}); }

float Entity2D::getY() const { return this->transform.getPosition().getY(); }

void Entity2D::setY(float y) { this->transform.setPosition({this->getX(), y}); }

void Entity2D::update(float) {}

Transform2D &Entity2D::getTransform() { return this->transform; }

const Transform2D &Entity2D::getTransform() const { return this->transform; }

} // namespace celeste::entity
