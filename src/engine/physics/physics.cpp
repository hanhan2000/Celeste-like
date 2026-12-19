#include "physics.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"

#include <algorithm>
#include <utility>
#include <vector>

void Physics2D::step(float dt) {
  this->contacts.clear();

  for (auto *body : this->bodies)
    body->beginStep();

  this->clearFlag(dt);
  this->integrate(dt);
  this->moveBodies(dt);
  this->detectGround();
  this->detectePairs();
}

void Physics2D::shutdown() {
  this->bodies.clear();
  this->contacts.clear();
  this->staticBodies.clear();
  this->nextStaticBodyHandle = 1;
}

void Physics2D::clearFlag(float dt) {
  for (auto *body : this->bodies) {
    body->setGrounded(false);
    body->setLandingSpeed(0.0f);
  }
}

void Physics2D::integrate(float dt) {
  for (auto *body : this->bodies) {
    if (body->getMode() != BodyMode::DYNAMIC)
      continue;

    Vec2 &vel = body->getVelocity();
    const float gravityScale = body->getGravityScale();
    const float step = this->gravity.getY() * gravityScale * dt;
    const float maxFallSpeed = body->getMaxFallSpeed();

    // 终速是逼近目标而非硬截断，保留 dash 结束时的向下动量
    if (vel.getY() < maxFallSpeed)
      vel.setY(std::min(vel.getY() + step, maxFallSpeed));
    else if (vel.getY() > maxFallSpeed)
      vel.setY(std::max(vel.getY() - step, maxFallSpeed));

    vel.setX(vel.getX() + this->gravity.getX() * gravityScale * dt);
  }
}

void Physics2D::moveBodies(float dt) {
  for (auto *body : this->bodies) {
    if (body->getMode() == BodyMode::STATIC)
      continue;

    Vec2 &pos = body->getPosition();
    Vec2 &vel = body->getVelocity();
    const Collider2D &collider = body->getCollider();

    const Vec2 horizontal{vel.getX() * dt, 0.0f};
    const SweepHit2D xHit = this->sweepBody(*body, horizontal);

    if (xHit.hit) {
      pos.setX(xHit.topLeft.getX() - collider.getOffset().getX());
      vel.setX(0.0f);
    } else {
      pos.setX(pos.getX() + horizontal.getX());
    }

    const Vec2 vertical{0.0f, vel.getY() * dt};
    const SweepHit2D yHit = this->sweepBody(*body, vertical);

    if (yHit.hit) {
      pos.setY(yHit.topLeft.getY() - collider.getOffset().getY());

      if (vel.getY() > 0.0f) {
        body->setGrounded(true);

        if (!body->getWasGrounded())
          body->setLandingSpeed(vel.getY());
      }

      vel.setY(0);
    } else {
      pos.setY(pos.getY() + vertical.getY());
    }
  }
}

void Physics2D::detectGround() {
  for (auto *body : this->bodies) {
    if (body->getMode() != BodyMode::DYNAMIC)
      continue;

    if (body->getGrounded() || body->getVelocity().getY() < 0.0f)
      continue;

    if (this->isBlocked(*body, {0.0f, 1.0f}))
      body->setGrounded(true);
  }
}

SweepHit2D Physics2D::sweepBody(const Body2D &body,
                                const Vec2 &motion) const {
  SweepHit2D result;

  const Collider2D &collider = body.getCollider();
  const Vec2 topLeft = body.getPosition() + collider.getOffset();
  const Vec2 &size = collider.getSize();

  auto consider = [&result](const SweepHit2D &hit) {
    if (!hit.hit)
      return;

    if (result.hit && hit.time >= result.time)
      return;

    result = hit;
  };

  if (body.getCollidesTerrian()) {
    for (const StaticBody &staticBody : this->staticBodies) {
      for (const RectShape2D &shape : staticBody.shapes)
        consider(sweepAABB(topLeft, size, motion, shape.topLeft, shape.size));
    }
  }

  if (!body.getSolid())
    return result;

  for (const Body2D *other : this->bodies) {
    if (other == &body || !other->getSolid())
      continue;

    const Collider2D &otherCollider = other->getCollider();
    const Vec2 otherTopLeft =
        other->getPosition() + otherCollider.getOffset();

    consider(sweepAABB(topLeft, size, motion, otherTopLeft,
                       otherCollider.getSize()));
  }

  return result;
}

bool Physics2D::isBlocked(const Body2D &body, const Vec2 &direction) const {
  const float length = direction.length();
  if (length <= 0.0f)
    return false;

  constexpr float PROBE_DISTANCE = 0.01f;
  return this->sweepBody(body, direction * (PROBE_DISTANCE / length)).hit;
}

bool Physics2D::isSolidAt(const Vec2 &point) const {
  auto contains = [&point](const Vec2 &topLeft, const Vec2 &size) {
    return point.getX() >= topLeft.getX() &&
           point.getX() < topLeft.getX() + size.getX() &&
           point.getY() >= topLeft.getY() &&
           point.getY() < topLeft.getY() + size.getY();
  };

  for (const StaticBody &staticBody : this->staticBodies) {
    for (const RectShape2D &shape : staticBody.shapes) {
      if (contains(shape.topLeft, shape.size))
        return true;
    }
  }

  for (const Body2D *body : this->bodies) {
    if (!body->getSolid())
      continue;

    const Collider2D &collider = body->getCollider();
    if (contains(body->getPosition() + collider.getOffset(), collider.getSize()))
      return true;
  }

  return false;
}

void Physics2D::detectePairs() {
  for (size_t i = 0; i < this->bodies.size(); i++) {
    for (size_t j = i + 1; j < this->bodies.size(); j++) {
      Body2D *a = this->bodies[i];
      Body2D *b = this->bodies[j];

      if (a->getMode() == BodyMode::STATIC && b->getMode() == BodyMode::STATIC)
        continue;

      if (!Physics2D::overlaps(*a, *b))
        continue;

      this->contacts.push_back({a, b});
    }
  }
}

void Physics2D::addBody(Body2D *body) {
  if (body == nullptr)
    return;

  this->bodies.push_back(body);
}

void Physics2D::removeBody(Body2D *body) {
  for (auto it = this->bodies.begin(); it != this->bodies.end(); it++) {
    if (*it != body)
      continue;

    this->bodies.erase(it);
    return;
  }
}

Physics2D::StaticBodyHandle Physics2D::createStaticBody(
    std::vector<RectShape2D> shapes) {
  const StaticBodyHandle handle = this->nextStaticBodyHandle++;

  this->staticBodies.push_back({handle, std::move(shapes)});

  return handle;
}

void Physics2D::destroyStaticBody(StaticBodyHandle handle) {
  for (auto it = this->staticBodies.begin(); it != this->staticBodies.end();
       ++it) {
    if (it->handle != handle)
      continue;

    this->staticBodies.erase(it);
    return;
  }
}

bool Physics2D::overlaps(const Body2D &a, const Body2D &b) {
  return Collider2D::overlaps(a.getCollider(), a.getPosition(), b.getCollider(),
                              b.getPosition());
}

const std::vector<Contact2D> &Physics2D::getContacts() const {
  return this->contacts;
}
