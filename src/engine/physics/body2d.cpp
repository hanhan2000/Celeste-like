#include "engine/physics/body2d.h"

#include "engine/physics/world2d.h"

#include <algorithm>
#include <limits>

namespace celeste::physics {

using namespace celeste::core;
using namespace celeste::math;

Body2D::~Body2D() { this->detach(); }

void Body2D::markDirty() {
  if (this->world != nullptr)
    this->world->markDirty();
}

void Body2D::attach(PhysicsWorld2D &world) {
  if (this->world == &world)
    return;

  this->detach();
  this->world = &world;
  world.addBody(this);
}

void Body2D::detach() {
  if (this->world == nullptr)
    return;

  PhysicsWorld2D *world = this->world;
  this->world = nullptr;
  world->removeBody(this);
}

void Body2D::setMode(BodyMode mode) {
  this->mode = mode;
  this->markDirty();
}

void Body2D::setEnabled(bool enabled) {
  this->enabled = enabled;
  this->markDirty();
}

void Body2D::setTransform(const Transform2D &transform) {
  this->transform = transform;
  this->markDirty();
}

void Body2D::setPosition(const Vec2 &position) {
  this->transform.setPosition(position);
  this->markDirty();
}

void Body2D::setRotation(float rotation) {
  this->transform.setRotation(rotation);
  this->markDirty();
}

Vec2 Body2D::getRenderPosition(float alpha) const {
  const Vec2 &previous = this->previousTransform.getPosition();
  const Vec2 &current = this->transform.getPosition();
  return previous + (current - previous) * alpha;
}

float Body2D::getRenderRotation(float alpha) const {
  const float previous = this->previousTransform.getRotation();
  const float current = this->transform.getRotation();
  return previous + (current - previous) * alpha;
}

void Body2D::setVelocity(const Vec2 &velocity) {
  this->velocity = velocity;
  this->markDirty();
}

void Body2D::setAngularVelocity(float angularVelocity) {
  this->angularVelocity = angularVelocity;
  this->markDirty();
}

void Body2D::setMass(float mass) {
  this->mass = std::max(mass, 0.0001f);
  this->inverseMass = 1.0f / this->mass;
  this->markDirty();
}

Collider2D &Body2D::addCollider(Shape2DPtr shape, const Vec2 &offset,
                                float rotation) {
  Collider2D collider(std::move(shape));
  collider.owner = this;
  collider.setOffset(offset);
  collider.setRotation(rotation);
  this->colliders.push_back(std::move(collider));
  this->markDirty();
  return this->colliders.back();
}

Collider2D &Body2D::addBoxCollider(const Vec2 &size, const Vec2 &offset) {
  const Vec2 halfSize = size * 0.5f;
  Collider2D collider(std::make_shared<BoxShape2D>(halfSize));
  collider.owner = this;
  collider.setOffset(offset);
  this->colliders.push_back(std::move(collider));
  this->markDirty();
  return this->colliders.back();
}

Collider2D &Body2D::addBoxColliderFromTopLeft(const Vec2 &size,
                                              const Vec2 &topLeft) {
  const Vec2 halfSize = size * 0.5f;
  Collider2D collider(std::make_shared<BoxShape2D>(halfSize));
  collider.owner = this;
  collider.setOffset(topLeft + halfSize);
  this->colliders.push_back(std::move(collider));
  this->markDirty();
  return this->colliders.back();
}

void Body2D::clearColliders() {
  this->colliders.clear();
  this->markDirty();
}

AABB2D Body2D::getBounds() const {
  AABB2D bounds{
      {std::numeric_limits<float>::max(), std::numeric_limits<float>::max()},
      {std::numeric_limits<float>::lowest(),
       std::numeric_limits<float>::lowest()}};

  for (const Collider2D &collider : this->colliders) {
    if (collider.getShape() == nullptr)
      continue;

    const Transform2D worldTransform =
        collider.getWorldTransform(this->transform);
    bounds.expand(collider.getShape()->computeAABB(worldTransform));
  }

  if (this->colliders.empty())
    return {{this->transform.getPosition().getX(),
             this->transform.getPosition().getY()},
            {this->transform.getPosition().getX(),
             this->transform.getPosition().getY()}};

  return bounds;
}

Vec2 Body2D::getBoundsSize() const {
  const AABB2D bounds = this->getBounds();
  return bounds.max - bounds.min;
}

void Body2D::applyForce(const Vec2 &force) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->force += force;
}

void Body2D::applyImpulse(const Vec2 &impulse) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->velocity += impulse * this->inverseMass;
}

void Body2D::addCustomPhysics(CustomPhysicsCallback2D &callback) {
  if (std::find(this->customPhysicsCallbacks.begin(),
                this->customPhysicsCallbacks.end(),
                &callback) == this->customPhysicsCallbacks.end())
    this->customPhysicsCallbacks.push_back(&callback);
}

void Body2D::removeCustomPhysics(CustomPhysicsCallback2D &callback) {
  this->customPhysicsCallbacks.erase(
      std::remove(this->customPhysicsCallbacks.begin(),
                  this->customPhysicsCallbacks.end(), &callback),
      this->customPhysicsCallbacks.end());
}

void Body2D::integratePosition(float dt) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->transform.setPosition(this->transform.getPosition() +
                              this->velocity * dt);
  if (!this->fixedRotation)
    this->transform.setRotation(this->transform.getRotation() +
                                this->angularVelocity * dt);
}

} // namespace celeste::physics
