#include "engine/physics/body3d.h"

#include "engine/physics/world3d.h"

#include <algorithm>
#include <limits>

Body3D::~Body3D() { this->detach(); }

void Body3D::markDirty() {
  if (this->world != nullptr)
    this->world->markDirty();
}

void Body3D::attach(PhysicsWorld3D &world) {
  if (this->world == &world)
    return;

  this->detach();
  this->world = &world;
  world.addBody(this);
}

void Body3D::detach() {
  if (this->world == nullptr)
    return;

  PhysicsWorld3D *world = this->world;
  this->world = nullptr;
  world->removeBody(this);
}

void Body3D::setMode(BodyMode mode) {
  this->mode = mode;
  this->markDirty();
}

void Body3D::setEnabled(bool enabled) {
  this->enabled = enabled;
  this->markDirty();
}

void Body3D::setTransform(const Transform3D &transform) {
  this->transform = transform;
  this->markDirty();
}

void Body3D::setPosition(const Vec3 &position) {
  this->transform.setPosition(position);
  this->markDirty();
}

void Body3D::setRotation(const Quat &rotation) {
  this->transform.setRotation(rotation);
  this->markDirty();
}

Transform3D Body3D::getRenderTransform(float alpha) const {
  Transform3D result;
  result.setPosition(
      this->previousTransform.getPosition() +
      (this->transform.getPosition() - this->previousTransform.getPosition()) *
          alpha);
  result.setRotation(Quat::interpolate(this->previousTransform.getRotation(),
                                       this->transform.getRotation(), alpha));
  result.setScale({1.0f, 1.0f, 1.0f});
  return result;
}

void Body3D::setVelocity(const Vec3 &velocity) {
  this->velocity = velocity;
  this->markDirty();
}

void Body3D::setAngularVelocity(const Vec3 &angularVelocity) {
  this->angularVelocity = angularVelocity;
  this->markDirty();
}

void Body3D::setMass(float mass) {
  this->mass = std::max(mass, 0.0001f);
  this->inverseMass = 1.0f / this->mass;
  this->markDirty();
}

void Body3D::setInertia(float inertia) {
  this->inertia = std::max(inertia, 0.0001f);
  this->inverseInertia = 1.0f / this->inertia;
  this->markDirty();
}

Collider3D &Body3D::addCollider(Shape3DPtr shape, const Vec3 &offset,
                                const Quat &rotation) {
  Collider3D collider(std::move(shape));
  collider.setOffset(offset);
  collider.setRotation(rotation);
  this->colliders.push_back(std::move(collider));
  this->markDirty();
  return this->colliders.back();
}

Collider3D &Body3D::addBoxCollider(const Vec3 &size, const Vec3 &offset) {
  Collider3D collider(std::make_shared<BoxShape3D>(size * 0.5f));
  collider.setOffset(offset);
  this->colliders.push_back(std::move(collider));
  this->markDirty();
  return this->colliders.back();
}

void Body3D::clearColliders() {
  this->colliders.clear();
  this->markDirty();
}

AABB3D Body3D::getBounds() const {
  AABB3D bounds{
      {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
       std::numeric_limits<float>::max()},
      {std::numeric_limits<float>::lowest(),
       std::numeric_limits<float>::lowest(),
       std::numeric_limits<float>::lowest()}};

  for (const Collider3D &collider : this->colliders) {
    if (collider.getShape() == nullptr)
      continue;

    const Transform3D worldTransform =
        collider.getWorldTransform(this->transform);
    bounds.expand(collider.getShape()->computeAABB(worldTransform));
  }

  if (this->colliders.empty()) {
    const Vec3 &position = this->transform.getPosition();
    return {position, position};
  }

  return bounds;
}

Vec3 Body3D::getBoundsSize() const {
  const AABB3D bounds = this->getBounds();
  return bounds.max - bounds.min;
}

void Body3D::applyForce(const Vec3 &force) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->force += force;
}

void Body3D::applyImpulse(const Vec3 &impulse) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->velocity += impulse * this->inverseMass;
}

void Body3D::beginStep() { this->previousTransform = this->transform; }

void Body3D::integratePosition(float dt) {
  if (this->mode != BodyMode::Dynamic || !this->enabled)
    return;

  this->transform.setPosition(this->transform.getPosition() +
                              this->velocity * dt);

  if (!this->fixedRotation) {
    const Vec3 angular = this->angularVelocity;
    if (angular.length() > 0.0001f) {
      const float angle = angular.length() * dt;
      const Quat delta = Quat::fromAxisAngle(angular.normalized(), angle);
      this->transform.setRotation(
          delta * this->transform.getRotation());
    }
  }
}
