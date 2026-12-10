#include "physics.h"
#include "engine/physics/body.h"

void Physics2D::step(float dt) {
  this->contacts.clear();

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

    body->getVelocity() = this->gravity * (body->getGravityScale() * dt);
  }
}

void Physics2D::moveTerrian(float dt) {
  if (this->terrian == nullptr)
    return;

  for (auto *body : this->bodies) {
    if (body->getMode() == BodyMode::STATIC || !body->getCollidesTerrian())
      continue;

    body->getPosition().setX(body->getPosition().getX() +
                             body->getVelocity().getX() * dt);
    body->getVelocity().setX(0.0f);

    body->getPosition().setY(body->getVelocity().getY() * dt);
    if (this->terrian->isSolidRect(
            body->getPosition().getX(), body->getPosition().getY(),
            body->getSize().getX(), body->getSize().getY())) {
      body->getPosition().setX(body->getPosition().getX() -
                               body->getVelocity().getX() * dt);

      if (body->getVelocity().getY() > 0.0f)
        body->setGrounded(true);

      body->getVelocity().setY(0.0f);
    }
  }
}

void Physics2D::detectePairs() {
  for (size_t i = 0; i < this->bodies.size(); ++i) {
    for (size_t j = 0; j < this->bodies.size(); ++j) {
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
  for (auto it = this->bodies.begin(); it != this->bodies.end(); ++it) {
    if (*it != body)
      continue;

    this->bodies.erase(it);
  }
}

bool Physics2D::overlaps(const Body2D &a, const Body2D &b) {
  return a.getPosition().getX() < b.getPosition().getX() + b.getSize().getX() &&
         a.getPosition().getX() + a.getSize().getX() > b.getPosition().getX() &&
         a.getPosition().getY() < b.getPosition().getY() + b.getSize().getY() &&
         a.getPosition().getY() + a.getSize().getY() > b.getPosition().getY();
}
