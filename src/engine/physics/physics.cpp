#include "physics.h"
#include "engine/core/transform.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"
#include <vector>

void Physics2D::step(float dt) {
  this->contacts.clear();

  for (auto *body : this->bodies)
    body->beginStep();

  this->clearFlag(dt);
  this->integrate(dt);
  this->moveTerrian(dt);
  this->detectePairs();
}

void Physics2D::clearFlag(float dt) {
  for (auto *body : this->bodies)
    body->setGrounded(false);
}

void Physics2D::integrate(float dt) {
  for (auto *body : this->bodies) {
    if (body->getMode() != BodyMode::DYNAMIC)
      continue;

    Vec2 &vel = body->getVelocity();
    vel += this->gravity * (body->getGravityScale() * dt);

    if (vel.getY() > 160.0f)
      vel.setY(160.0f);
  }
}

void Physics2D::moveTerrian(float dt) {
  if (this->terrian == nullptr)
    return;

  for (auto *body : this->bodies) {
    if (body->getMode() == BodyMode::STATIC || !body->getCollidesTerrian())
      continue;

    Vec2 &pos = body->getPosition();
    Vec2 &vel = body->getVelocity();
    const Vec2 size = body->getSize();

    const float oldX = pos.getX();
    pos.setX(oldX + vel.getX() * dt);

    if (this->terrian->isSolidRect(pos.getX(), pos.getY(), size.getX(),
                                   size.getY())) {
      pos.setX(oldX);
      vel.setX(0.0f);
    }

    const float oldY = pos.getY();
    pos.setY(oldY + vel.getY() * dt);

    if (this->terrian->isSolidRect(pos.getX(), pos.getY(), size.getX(),
                                   size.getY())) {
      pos.setY(oldY);

      if (vel.getY() > 0.0f)
        body->setGrounded(true);

      vel.setY(0);
    }
  }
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

bool Physics2D::overlaps(const Body2D &a, const Body2D &b) {
  return a.getPosition().getX() < b.getPosition().getX() + b.getSize().getX() &&
         a.getPosition().getX() + a.getSize().getX() > b.getPosition().getX() &&
         a.getPosition().getY() < b.getPosition().getY() + b.getSize().getY() &&
         a.getPosition().getY() + a.getSize().getY() > b.getPosition().getY();
}

void Physics2D::setTerrian(const Terrian2D *terrian) {
  this->terrian = terrian;
}

const std::vector<Contact2D> &Physics2D::getContacts() const {
  return this->contacts;
}

void Physics2D::present(float alpha) {
  for (auto *body : this->bodies) {
    Transform2D *transform = body->getTransform();
    if (transform == nullptr)
      continue;

    transform->setPosition(body->getPreviousPosition() +
                           (body->getPosition() - body->getPreviousPosition()) *
                               alpha);
  }
}
