#include "engine/physics/character2d.h"

#include "engine/physics/body2d.h"
#include "engine/physics/queries.h"
#include "engine/physics/world2d.h"

#include <algorithm>
#include <cmath>

namespace celeste::physics {

using namespace celeste::math;

CharacterController2D::~CharacterController2D() { this->detach(); }

void CharacterController2D::attach(PhysicsWorld2D &world, Body2D &body) {
  if (this->world != nullptr)
    this->detach();

  this->world = &world;
  this->body = &body;
  this->velocity = {};
  this->grounded = false;
  this->previousGrounded = false;
  this->landingSpeed = 0.0f;
  this->hitCeiling = false;
  this->support = nullptr;
  this->externalSupport = nullptr;
  this->clearSupportVelocity();

  body.attach(world);
  body.setMode(BodyMode::Kinematic);
  body.externallyDriven = true;
  world.addController(this);
}

void CharacterController2D::detach() {
  this->support = nullptr;
  this->externalSupport = nullptr;
  this->clearSupportVelocity();

  if (this->world == nullptr)
    return;

  this->world->removeController(this);
  if (this->body != nullptr)
    this->body->externallyDriven = false;
  this->body = nullptr;
  this->world = nullptr;
}

void CharacterController2D::step(float dt) {
  if (this->world == nullptr || this->body == nullptr)
    return;

  this->hitCeiling = false;
  this->support = nullptr;

  if (this->body->getMode() != BodyMode::Kinematic || !this->body->isEnabled())
    return;

  this->previousGrounded = this->grounded;
  this->grounded = false;
  this->landingSpeed = 0.0f;

  const Vec2 gravity = this->world->getGravity() * this->gravityScale;
  this->velocity.setX(this->velocity.getX() + gravity.getX() * dt);

  const float gravityStep = gravity.getY() * dt;
  const float fallLimit =
      gravity.getY() >= 0.0f ? this->maxFallSpeed : -this->maxFallSpeed;
  const float fallStep = std::fabs(gravityStep);
  const float vy = this->velocity.getY();
  this->velocity.setY(vy > fallLimit
                          ? std::max(vy - fallStep, fallLimit)
                          : std::min(vy + fallStep, fallLimit));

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
      if (!this->previousGrounded)
        this->landingSpeed = this->velocity.getY();
      this->grounded = true;
      this->support = hit.body;
    }
    if (this->velocity.getY() < 0.0f)
      this->hitCeiling = true;
    this->velocity.setY(0.0f);
  } else {
    this->body->setPosition(this->body->getPosition() + vertical);
  }

  if (!this->grounded && this->velocity.getY() >= 0.0f) {
    ShapeCastHit2D probeHit;
    if (this->world->sweepBody(*this->body, {0.0f, 0.01f}, probeHit, filter)) {
      this->grounded = true;
      this->support = probeHit.body;
    }
  }

  if (this->externalSupport != nullptr && this->externalSupport->isEnabled())
    this->support = this->externalSupport;
}

void CharacterController2D::postStep(float dt) {
  Body2D *support = this->support;
  this->support = nullptr;

  if (support == nullptr || this->body == nullptr ||
      !this->body->isEnabled() ||
      this->body->getMode() != BodyMode::Kinematic) {
    this->updateSupportVelocity({}, dt);
    return;
  }

  const Vec2 displacement =
      support->getPosition() - support->getPreviousTransform().getPosition();

  this->updateSupportVelocity(displacement * (1.0f / dt), dt);
  this->followSupport(*support, displacement);
}

void CharacterController2D::followSupport(const Body2D &support,
                                          const Vec2 &displacement) {
  if (displacement.getX() == 0.0f && displacement.getY() == 0.0f)
    return;

  QueryFilter2D filter;
  filter.exclude = this->body;
  filter.extraExcludes.push_back(&support);

  Vec2 applied{};

  if (displacement.getX() != 0.0f) {
    const Vec2 horizontal{displacement.getX(), 0.0f};
    ShapeCastHit2D hit;
    const float amount =
        this->world->sweepBody(*this->body, horizontal, hit, filter)
            ? hit.time
            : 1.0f;
    const Vec2 motion = horizontal * amount;
    this->body->setPosition(this->body->getPosition() + motion);
    applied.setX(motion.getX());
  }

  if (displacement.getY() != 0.0f) {
    const Vec2 vertical{0.0f, displacement.getY()};
    ShapeCastHit2D hit;
    const float amount =
        this->world->sweepBody(*this->body, vertical, hit, filter)
            ? hit.time
            : 1.0f;
    const Vec2 motion = vertical * amount;
    this->body->setPosition(this->body->getPosition() + motion);
    applied.setY(motion.getY());
  }

  const Vec2 blocked = displacement - applied;
  if (blocked.getX() != 0.0f || blocked.getY() != 0.0f)
    this->body->handlePushBlocked(blocked, support);
}

void CharacterController2D::updateSupportVelocity(const Vec2 &velocity,
                                                 float dt) {
  this->supportVelocity = velocity;

  if (velocity.getX() != 0.0f || velocity.getY() != 0.0f) {
    this->lastSupportVelocity = velocity;
    this->supportVelocityTimer =
        CharacterController2D::SUPPORT_VELOCITY_GRACE_TIME;
    return;
  }

  if (this->supportVelocityTimer <= 0.0f)
    return;

  this->supportVelocityTimer -= dt;
  if (this->supportVelocityTimer <= 0.0f) {
    this->supportVelocityTimer = 0.0f;
    this->lastSupportVelocity = {};
  }
}

const Vec2 &CharacterController2D::getSupportVelocity() const {
  if (this->supportVelocity.getX() != 0.0f ||
      this->supportVelocity.getY() != 0.0f)
    return this->supportVelocity;
  return this->lastSupportVelocity;
}

void CharacterController2D::clearSupportVelocity() {
  this->supportVelocity = {};
  this->lastSupportVelocity = {};
  this->supportVelocityTimer = 0.0f;
}

} // namespace celeste::physics
