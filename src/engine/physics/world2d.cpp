#include "engine/physics/world2d.h"

#include "engine/physics/character2d.h"

#include <algorithm>
#include <cmath>
#include <limits>

void PhysicsWorld2D::addBody(Body2D *body) {
  if (body == nullptr)
    return;

  if (std::find(this->bodies.begin(), this->bodies.end(), body) !=
      this->bodies.end())
    return;

  this->bodies.push_back(body);
  this->markDirty();
}

void PhysicsWorld2D::removeBody(Body2D *body) {
  this->bodies.erase(
      std::remove(this->bodies.begin(), this->bodies.end(), body),
      this->bodies.end());
  this->markDirty();
}

void PhysicsWorld2D::addController(CharacterController2D *controller) {
  if (controller == nullptr)
    return;

  if (std::find(this->controllers.begin(), this->controllers.end(),
                controller) != this->controllers.end())
    return;

  this->controllers.push_back(controller);
  this->markDirty();
}

void PhysicsWorld2D::removeController(CharacterController2D *controller) {
  this->controllers.erase(
      std::remove(this->controllers.begin(), this->controllers.end(),
                  controller),
      this->controllers.end());
  this->markDirty();
}

void PhysicsWorld2D::addListener(PhysicsListener2D *listener) {
  if (listener == nullptr)
    return;

  if (std::find(this->listeners.begin(), this->listeners.end(), listener) !=
      this->listeners.end())
    return;

  this->listeners.push_back(listener);
}

void PhysicsWorld2D::removeListener(PhysicsListener2D *listener) {
  this->listeners.erase(
      std::remove(this->listeners.begin(), this->listeners.end(), listener),
      this->listeners.end());
}

void PhysicsWorld2D::refreshBroadphase() {
  if (!this->broadphaseDirty)
    return;

  this->broadphase.clear();
  this->colliderRefs.clear();

  for (Body2D *body : this->bodies) {
    if (body == nullptr || !body->enabled)
      continue;

    for (Collider2D &collider : body->colliders) {
      if (collider.shape == nullptr)
        continue;

      const Transform2D worldTransform =
          collider.getWorldTransform(body->transform);
      ColliderRef ref;
      ref.body = body;
      ref.collider = &collider;
      ref.bounds = collider.shape->computeAABB(worldTransform);

      const int id = static_cast<int>(this->colliderRefs.size());
      this->colliderRefs.push_back(ref);
      this->broadphase.insert(id, ref.bounds);
    }
  }

  this->broadphaseDirty = false;
}

void PhysicsWorld2D::beginStep() {
  for (Body2D *body : this->bodies) {
    if (body != nullptr)
      body->beginStep();
  }
}

void PhysicsWorld2D::stepCharacters(float dt) {
  for (CharacterController2D *controller : this->controllers) {
    if (controller != nullptr)
      controller->step(dt);
  }
}

void PhysicsWorld2D::integrateVelocities(float dt) {
  for (Body2D *body : this->bodies) {
    if (body == nullptr || !body->enabled ||
        body->mode != BodyMode::Dynamic)
      continue;

    const Vec2 gravity = this->gravity * body->gravityScale;
    const Vec2 acceleration =
        gravity + body->force * body->inverseMass;
    body->velocity += acceleration * dt;

    const float linearFactor =
        1.0f / (1.0f + std::max(body->linearDamping, 0.0f) * dt);
    const float angularFactor =
        1.0f / (1.0f + std::max(body->angularDamping, 0.0f) * dt);
    body->velocity = body->velocity * linearFactor;
    body->angularVelocity *= angularFactor;
    body->force = {};
  }
}

void PhysicsWorld2D::moveKinematicBodies(float dt) {
  for (Body2D *body : this->bodies) {
    if (body == nullptr || !body->enabled ||
        body->mode != BodyMode::Kinematic || body->externallyDriven)
      continue;

    const Vec2 motion = body->velocity * dt;
    if (motion.length() <= 0.000001f)
      continue;

    QueryFilter2D filter;
    filter.exclude = body;

    ShapeCastHit2D hit;
    if (this->sweepBody(*body, motion, hit, filter)) {
      body->setPosition(body->getPosition() + motion * hit.time);
      body->velocity = {};
      body->angularVelocity = 0.0f;
    } else {
      body->setPosition(body->getPosition() + motion);
      if (body->angularVelocity != 0.0f)
        body->setRotation(body->getRotation() + body->angularVelocity * dt);
    }
  }
}

void PhysicsWorld2D::generateContacts() {
  this->refreshBroadphase();

  for (std::size_t i = 0; i < this->colliderRefs.size(); i++) {
    const ColliderRef &a = this->colliderRefs[i];

    std::vector<int> candidates;
    this->broadphase.query(a.bounds, candidates);

    const Transform2D ta = a.collider->getWorldTransform(a.body->transform);

    for (int id : candidates) {
      if (id <= static_cast<int>(i) ||
          id >= static_cast<int>(this->colliderRefs.size()))
        continue;

      const ColliderRef &b = this->colliderRefs[id];
      if (a.body == b.body)
        continue;
      if (a.body->mode == BodyMode::Static &&
          b.body->mode == BodyMode::Static)
        continue;
      if (!a.body->filter.collidesWith(b.body->filter))
        continue;

      const Transform2D tb = b.collider->getWorldTransform(b.body->transform);
      if (a.collider->shape == nullptr || b.collider->shape == nullptr)
        continue;

      const std::optional<Manifold2D> manifold =
          this->dispatcher.collide(*a.collider->shape, ta, *b.collider->shape,
                                   tb);
      if (!manifold.has_value())
        continue;

      Contact2D contact;
      contact.a = a.body;
      contact.b = b.body;
      contact.ca = a.collider;
      contact.cb = b.collider;
      contact.normal = manifold->normal;
      contact.point = manifold->point;
      contact.penetration = manifold->penetration;
      contact.friction =
          std::sqrt(std::max(0.0f, a.collider->material.friction *
                                      b.collider->material.friction));
      contact.restitution =
          std::max(a.collider->material.restitution,
                   b.collider->material.restitution);
      contact.sensor = a.collider->sensor || b.collider->sensor;
      this->contacts.push_back(contact);
    }
  }
}

void PhysicsWorld2D::solveContacts(float dt) {
  (void)dt;

  for (int iteration = 0; iteration < 8; iteration++) {
    for (Contact2D &contact : this->contacts) {
      if (contact.sensor || contact.a == nullptr || contact.b == nullptr)
        continue;

      Body2D *a = contact.a;
      Body2D *b = contact.b;
      const float invMassA = a->getInverseMass();
      const float invMassB = b->getInverseMass();
      if (invMassA <= 0.0f && invMassB <= 0.0f)
        continue;

      const Vec2 rA = contact.point - a->transform.getPosition();
      const Vec2 rB = contact.point - b->transform.getPosition();
      const Vec2 velocityA =
          a->velocity +
          Vec2{-a->angularVelocity * rA.getY(), a->angularVelocity * rA.getX()};
      const Vec2 velocityB =
          b->velocity +
          Vec2{-b->angularVelocity * rB.getY(), b->angularVelocity * rB.getX()};
      const Vec2 relativeVelocity = velocityB - velocityA;
      const float normalVelocity =
          Vec2::dot(relativeVelocity, contact.normal);
      if (normalVelocity > 0.0f)
        continue;

      const float normalMass = invMassA + invMassB;
      if (normalMass <= 0.0f)
        continue;

      const float restitution = contact.restitution;
      const float normalImpulse =
          -(1.0f + restitution) * normalVelocity / normalMass;
      const Vec2 impulse = contact.normal * normalImpulse;

      a->velocity -= impulse * invMassA;
      b->velocity += impulse * invMassB;

      const Vec2 tangent{-contact.normal.getY(), contact.normal.getX()};
      const Vec2 tangentVelocity = velocityB - velocityA;
      const float tangentVelocityAlong =
          Vec2::dot(tangentVelocity, tangent);
      const float tangentMass = invMassA + invMassB;
      if (tangentMass <= 0.0f)
        continue;

      float tangentImpulse = -tangentVelocityAlong / tangentMass;
      const float maxFriction = contact.friction * std::fabs(normalImpulse);
      tangentImpulse =
          std::clamp(tangentImpulse, -maxFriction, maxFriction);
      const Vec2 frictionImpulse = tangent * tangentImpulse;

      a->velocity -= frictionImpulse * invMassA;
      b->velocity += frictionImpulse * invMassB;
    }
  }
}

void PhysicsWorld2D::integratePositions(float dt) {
  for (Body2D *body : this->bodies) {
    if (body != nullptr)
      body->integratePosition(dt);
  }
  this->markDirty();
}

void PhysicsWorld2D::correctPositions() {
  constexpr float slop = 0.001f;
  constexpr float correctionPercent = 0.8f;

  for (Contact2D &contact : this->contacts) {
    if (contact.sensor || contact.a == nullptr || contact.b == nullptr)
      continue;

    Body2D *a = contact.a;
    Body2D *b = contact.b;
    const float invMassA = a->getInverseMass();
    const float invMassB = b->getInverseMass();
    const float sum = invMassA + invMassB;
    if (sum <= 0.0f)
      continue;

    const float penetration =
        std::max(contact.penetration - slop, 0.0f);
    if (penetration <= 0.0f)
      continue;

    const Vec2 correction =
        contact.normal * (penetration * correctionPercent / sum);
    if (invMassA > 0.0f)
      a->setPosition(a->getPosition() - correction * invMassA);
    if (invMassB > 0.0f)
      b->setPosition(b->getPosition() + correction * invMassB);
  }
}

std::pair<std::uintptr_t, std::uintptr_t>
PhysicsWorld2D::contactKey(const Contact2D &contact) {
  const auto a = reinterpret_cast<std::uintptr_t>(contact.a);
  const auto b = reinterpret_cast<std::uintptr_t>(contact.b);
  return a < b ? std::make_pair(a, b) : std::make_pair(b, a);
}

void PhysicsWorld2D::emitEvents() {
  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact2D> current;

  for (const Contact2D &contact : this->contacts) {
    if (contact.a == nullptr || contact.b == nullptr)
      continue;
    current[PhysicsWorld2D::contactKey(contact)] = contact;
  }

  for (const auto &entry : current) {
    const auto it = this->activeContacts.find(entry.first);
    const ContactPhase phase =
        it == this->activeContacts.end() ? ContactPhase::Begin
                                         : ContactPhase::Stay;

    for (PhysicsListener2D *listener : this->listeners) {
      if (listener == nullptr)
        continue;
      if (entry.second.sensor)
        listener->onTrigger(phase, entry.second);
      else
        listener->onContact(phase, entry.second);
    }
  }

  for (const auto &entry : this->activeContacts) {
    if (current.find(entry.first) != current.end())
      continue;

    for (PhysicsListener2D *listener : this->listeners) {
      if (listener == nullptr)
        continue;
      if (entry.second.sensor)
        listener->onTrigger(ContactPhase::End, entry.second);
      else
        listener->onContact(ContactPhase::End, entry.second);
    }
  }

  this->activeContacts = std::move(current);
}

void PhysicsWorld2D::step(float dt) {
  if (dt <= 0.0f)
    return;

  this->contacts.clear();
  this->beginStep();
  this->refreshBroadphase();

  this->stepCharacters(dt);
  this->integrateVelocities(dt);
  this->moveKinematicBodies(dt);

  this->refreshBroadphase();
  this->generateContacts();
  this->solveContacts(dt);
  this->integratePositions(dt);
  this->correctPositions();
  this->emitEvents();
  this->refreshBroadphase();
}

bool PhysicsWorld2D::isBlocked(const Body2D &body, const Vec2 &direction,
                               const QueryFilter2D &filter) {
  const float length = direction.length();
  if (length <= 0.0f)
    return false;

  QueryFilter2D query = filter;
  query.exclude = &body;

  ShapeCastHit2D hit;
  const Vec2 motion = direction * (0.01f / length);
  return this->sweepBody(body, motion, hit, query);
}

bool PhysicsWorld2D::sweepBody(const Body2D &body, const Vec2 &motion,
                               ShapeCastHit2D &hit,
                               const QueryFilter2D &filter) {
  this->refreshBroadphase();

  bool found = false;
  float bestTime = 1.0f;

  for (const Collider2D &collider : body.colliders) {
    if (collider.shape == nullptr)
      continue;

    const Transform2D transform =
        collider.getWorldTransform(body.transform);
    AABB2D bounds = collider.shape->computeAABB(transform);
    AABB2D sweptBounds = bounds;
    sweptBounds.min += motion;
    sweptBounds.max += motion;
    sweptBounds.expand(bounds);

    std::vector<int> candidates;
    this->broadphase.query(sweptBounds, candidates);

    for (int id : candidates) {
      if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
        continue;

      const ColliderRef &other = this->colliderRefs[id];
      if (other.body == nullptr || other.body == &body ||
          !other.body->enabled ||
          other.collider == nullptr || other.collider->shape == nullptr)
        continue;
      if (filter.exclude != nullptr && filter.exclude == other.body)
        continue;
      if (!filter.includeSensors && other.collider->sensor)
        continue;
      if ((other.body->filter.layer & filter.mask) == 0u)
        continue;
      if (!body.getFilter().collidesWith(other.body->filter))
        continue;

      const Transform2D otherTransform =
          other.collider->getWorldTransform(other.body->transform);

      float time = 1.0f;
      Vec2 normal;
      Vec2 point;
      if (!sweepShape2D(*collider.shape, transform, motion,
                        *other.collider->shape, otherTransform,
                        this->dispatcher, time, normal, point))
        continue;

      if (found && time >= bestTime)
        continue;

      found = true;
      bestTime = time;
      hit.hit = true;
      hit.time = time;
      hit.normal = normal;
      hit.point = point;
      hit.body = other.body;
      hit.collider = other.collider;
    }
  }

  return found;
}

bool PhysicsWorld2D::sweep(const Shape2D &shape, const Transform2D &transform,
                           const Vec2 &motion, ShapeCastHit2D &hit,
                           const QueryFilter2D &filter) {
  this->refreshBroadphase();

  AABB2D bounds = shape.computeAABB(transform);
  AABB2D sweptBounds = bounds;
  sweptBounds.min += motion;
  sweptBounds.max += motion;
  sweptBounds.expand(bounds);

  std::vector<int> candidates;
  this->broadphase.query(sweptBounds, candidates);

  bool found = false;
  float bestTime = 1.0f;

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || !other.body->enabled ||
        other.collider == nullptr || other.collider->shape == nullptr)
      continue;
    if (filter.exclude != nullptr && filter.exclude == other.body)
      continue;
    if (!filter.includeSensors && other.collider->sensor)
      continue;
    if ((other.body->filter.layer & filter.mask) == 0u)
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    float time = 1.0f;
    Vec2 normal;
    Vec2 point;
    if (!sweepShape2D(shape, transform, motion, *other.collider->shape,
                      otherTransform, this->dispatcher, time, normal, point))
      continue;

    if (found && time >= bestTime)
      continue;

    found = true;
    bestTime = time;
    hit.hit = true;
    hit.time = time;
    hit.normal = normal;
    hit.point = point;
    hit.body = other.body;
    hit.collider = other.collider;
  }

  return found;
}

bool PhysicsWorld2D::raycast(const Vec2 &origin, const Vec2 &direction,
                             float maxDistance, RaycastHit2D &hit,
                             const QueryFilter2D &filter) {
  this->refreshBroadphase();

  const Vec2 rayDirection = direction.normalized();
  if (rayDirection.length() <= 0.000001f)
    return false;

  AABB2D bounds{{origin.getX(), origin.getY()},
                {origin.getX(), origin.getY()}};
  const Vec2 end = origin + rayDirection * maxDistance;
  bounds.expand(end);

  std::vector<int> candidates;
  this->broadphase.query(bounds, candidates);

  bool found = false;
  float bestDistance = maxDistance;

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || !other.body->enabled ||
        other.collider == nullptr || other.collider->shape == nullptr)
      continue;
    if (filter.exclude != nullptr && filter.exclude == other.body)
      continue;
    if (!filter.includeSensors && other.collider->sensor)
      continue;
    if ((other.body->filter.layer & filter.mask) == 0u)
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    float distance = 0.0f;
    Vec2 normal;
    Vec2 point;
    if (!raycastShape2D(*other.collider->shape, otherTransform, origin,
                        rayDirection, maxDistance, distance, normal, point))
      continue;

    if (found && distance >= bestDistance)
      continue;

    found = true;
    bestDistance = distance;
    hit.hit = true;
    hit.distance = distance;
    hit.point = point;
    hit.normal = normal;
    hit.body = other.body;
    hit.collider = other.collider;
  }

  return found;
}

std::vector<OverlapResult2D>
PhysicsWorld2D::overlap(const Shape2D &shape, const Transform2D &transform,
                        const QueryFilter2D &filter) {
  this->refreshBroadphase();

  std::vector<OverlapResult2D> results;
  const AABB2D bounds = shape.computeAABB(transform);

  std::vector<int> candidates;
  this->broadphase.query(bounds, candidates);

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || !other.body->enabled ||
        other.collider == nullptr || other.collider->shape == nullptr)
      continue;
    if (filter.exclude != nullptr && filter.exclude == other.body)
      continue;
    if (!filter.includeSensors && other.collider->sensor)
      continue;
    if ((other.body->filter.layer & filter.mask) == 0u)
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    if (!this->dispatcher
             .collide(shape, transform, *other.collider->shape, otherTransform)
             .has_value())
      continue;

    results.push_back({other.body, other.collider});
  }

  return results;
}

bool PhysicsWorld2D::isSolidAt(const Vec2 &point,
                               const QueryFilter2D &filter) {
  this->refreshBroadphase();

  AABB2D bounds{{point.getX(), point.getY()}, {point.getX(), point.getY()}};
  std::vector<int> candidates;
  this->broadphase.query(bounds, candidates);

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || !other.body->enabled ||
        other.collider == nullptr || other.collider->shape == nullptr)
      continue;
    if (filter.exclude != nullptr && filter.exclude == other.body)
      continue;
    if (!filter.includeSensors && other.collider->sensor)
      continue;
    if ((other.body->filter.layer & filter.mask) == 0u)
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    if (pointInShape2D(*other.collider->shape, otherTransform, point))
      return true;
  }

  return false;
}
