#include "engine/physics/character3d.h"

#include "engine/physics/body3d.h"
#include "engine/physics/queries.h"
#include "engine/physics/world3d.h"

#include <algorithm>
#include <cmath>

void CharacterController3D::attach(PhysicsWorld3D &world, Body3D &body) {
  if (this->world != nullptr)
    this->detach();

  this->world = &world;
  this->body = &body;
  this->velocity = {};
  this->grounded = false;
  this->wasGrounded = false;
  this->landingSpeed = 0.0f;

  body.attach(world);
  body.setMode(BodyMode::Kinematic);
  body.markExternallyDriven(true);
  world.addController(this);
}

void CharacterController3D::detach() {
  if (this->world == nullptr)
    return;

  this->world->removeController(this);
  if (this->body != nullptr)
    this->body->markExternallyDriven(false);
  this->body = nullptr;
  this->world = nullptr;
}

bool CharacterController3D::isBlocked(const Vec3 &direction) {
  if (this->world == nullptr || this->body == nullptr)
    return false;

  return this->world->isBlocked(*this->body, direction);
}

void CharacterController3D::step(float dt) {
  if (this->world == nullptr || this->body == nullptr)
    return;
  if (this->body->getMode() != BodyMode::Kinematic || !this->body->isEnabled())
    return;

  this->wasGrounded = this->grounded;
  this->grounded = false;
  this->landingSpeed = 0.0f;

  if (this->applyGravity) {
    const Vec3 gravity = this->world->getGravity() * this->gravityScale;
    this->velocity.x += gravity.x * dt;
    this->velocity.z += gravity.z * dt;

    const float gravityStep = gravity.y * dt;
    if (this->velocity.y < this->maxFallSpeed)
      this->velocity.y =
          std::min(this->velocity.y + gravityStep, this->maxFallSpeed);
    else if (this->velocity.y > this->maxFallSpeed)
      this->velocity.y =
          std::max(this->velocity.y + gravityStep, this->maxFallSpeed);
  }

  QueryFilter3D filter;
  filter.exclude = this->body;

  const Vec3 xMotion{this->velocity.x * dt, 0.0f, 0.0f};
  ShapeCastHit3D hit;
  if (this->world->sweepBody(*this->body, xMotion, hit, filter)) {
    this->body->setPosition(this->body->getPosition() + xMotion * hit.time);
    this->velocity.x = 0.0f;
  } else {
    this->body->setPosition(this->body->getPosition() + xMotion);
  }

  const Vec3 zMotion{0.0f, 0.0f, this->velocity.z * dt};
  if (this->world->sweepBody(*this->body, zMotion, hit, filter)) {
    this->body->setPosition(this->body->getPosition() + zMotion * hit.time);
    this->velocity.z = 0.0f;
  } else {
    this->body->setPosition(this->body->getPosition() + zMotion);
  }

  const Vec3 yMotion{0.0f, this->velocity.y * dt, 0.0f};
  if (this->world->sweepBody(*this->body, yMotion, hit, filter)) {
    this->body->setPosition(this->body->getPosition() + yMotion * hit.time);
    if (this->velocity.y > 0.0f) {
      if (!this->wasGrounded)
        this->landingSpeed = this->velocity.y;
      this->grounded = true;
    }
    this->velocity.y = 0.0f;
  } else {
    this->body->setPosition(this->body->getPosition() + yMotion);
  }

  if (!this->grounded && this->velocity.y >= 0.0f) {
    if (this->world->isBlocked(*this->body, {0.0f, 1.0f, 0.0f}, filter))
      this->grounded = true;
  }
}
