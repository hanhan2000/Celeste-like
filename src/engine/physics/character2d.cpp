#include "engine/physics/character2d.h"

#include "engine/physics/body2d.h"
#include "engine/physics/queries.h"
#include "engine/physics/world2d.h"

#include <algorithm>
#include <cmath>

void CharacterController2D::attach(PhysicsWorld2D &world, Body2D &body) {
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

void CharacterController2D::detach() {
  if (this->world == nullptr)
    return;

  this->world->removeController(this);
  if (this->body != nullptr)
    this->body->markExternallyDriven(false);
  this->body = nullptr;
  this->world = nullptr;
}

bool CharacterController2D::isBlocked(const Vec2 &direction) {
  if (this->world == nullptr || this->body == nullptr)
    return false;

  return this->world->isBlocked(*this->body, direction);
}

void CharacterController2D::step(float dt) {
  if (this->world == nullptr || this->body == nullptr)
    return;

  this->hitCeiling = false;

  if (this->body->getMode() != BodyMode::Kinematic || !this->body->isEnabled())
    return;

  this->wasGrounded = this->grounded;
  this->grounded = false;
  this->landingSpeed = 0.0f;

  if (this->applyGravity) {
    const Vec2 gravity = this->world->getGravity() * this->gravityScale;
    this->velocity.setX(this->velocity.getX() + gravity.getX() * dt);

    const float gravityStep = gravity.getY() * dt;
    if (this->velocity.getY() < this->maxFallSpeed)
      this->velocity.setY(
          std::min(this->velocity.getY() + gravityStep, this->maxFallSpeed));
    else if (this->velocity.getY() > this->maxFallSpeed)
      this->velocity.setY(
          std::max(this->velocity.getY() + gravityStep, this->maxFallSpeed));
  }

  QueryFilter2D filter;
  filter.exclude = this->body;

  const Vec2 horizontal{this->velocity.getX() * dt, 0.0f};
  ShapeCastHit2D hit;
  if (this->world->sweepBody(*this->body, horizontal, hit, filter)) {
    this->body->setPosition(this->body->getPosition() + horizontal * hit.time);
    this->velocity.setX(0.0f);
  } else {
    this->body->setPosition(this->body->getPosition() + horizontal);
  }

  const Vec2 vertical{0.0f, this->velocity.getY() * dt};
  if (this->world->sweepBody(*this->body, vertical, hit, filter)) {
    this->body->setPosition(this->body->getPosition() + vertical * hit.time);
    if (this->velocity.getY() > 0.0f) {
      if (!this->wasGrounded)
        this->landingSpeed = this->velocity.getY();
      this->grounded = true;
    }
    if (this->velocity.getY() < 0.0f)
      this->hitCeiling = true;
    this->velocity.setY(0.0f);
  } else {
    this->body->setPosition(this->body->getPosition() + vertical);
  }

  if (!this->grounded && this->velocity.getY() >= 0.0f) {
    if (this->world->isBlocked(*this->body, {0.0f, 1.0f}, filter))
      this->grounded = true;
  }
}
