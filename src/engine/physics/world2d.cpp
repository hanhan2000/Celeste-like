#include "engine/physics/world2d.h"

#include "engine/physics/character2d.h"
#include "engine/physics/collision2d.h"
#include "engine/physics/collision_interaction.h"
#include "engine/physics/contact_modifier.h"

#include <algorithm>
#include <cmath>

namespace celeste::physics {

using namespace celeste::core;
using namespace celeste::math;

namespace {

constexpr int MAX_PUSH_ITERATIONS = 8;
constexpr float MIN_PUSH_MOTION = 0.000001f;

bool matchesQuery(const Body2D &body, const Collider2D &collider,
                  const QueryFilter2D &filter, std::uint32_t mask) {
  if (!body.isEnabled() || collider.getShape() == nullptr)
    return false;
  if (filter.exclude == &body)
    return false;
  if (std::find(filter.extraExcludes.begin(), filter.extraExcludes.end(),
                &body) != filter.extraExcludes.end())
    return false;
  if (!filter.includeSensors && collider.isSensor())
    return false;
  return (body.getFilter().layer & mask) != 0u;
}

bool matchesBodyQuery(const Body2D &source, const Body2D &other,
                      const Collider2D &collider, const QueryFilter2D &filter) {
  if (&source == &other)
    return false;
  if (!source.getFilter().collidesWith(other.getFilter()))
    return false;
  return matchesQuery(other, collider, filter, filter.mask);
}

using AllowInteraction2D = bool (CollisionInteraction2D::*)(
    const CollisionInteractionContext2D &) const;

bool allowsInteractions(const Body2D &selfBody, const Collider2D &selfCollider,
                        const Body2D *otherBody,
                        const Collider2D *otherCollider,
                        const AABB2D &selfBounds, const AABB2D &otherBounds,
                        const CollisionInteractionContext2D &base,
                        AllowInteraction2D allow) {
  if (selfCollider.getInteractions().empty())
    return true;

  CollisionInteractionContext2D context = base;
  context.selfBody = &selfBody;
  context.selfCollider = &selfCollider;
  context.otherBody = otherBody;
  context.otherCollider = otherCollider;
  context.selfBounds = selfBounds;
  context.otherBounds = otherBounds;

  for (const CollisionInteraction2D *interaction :
       selfCollider.getInteractions()) {
    if (interaction != nullptr && !(interaction->*allow)(context))
      return false;
  }

  return true;
}

} // namespace

bool PhysicsWorld2D::tryPushBody(Body2D &body, const Vec2 &displacement,
                                 Vec2 &blocked) {
  QueryFilter2D filter;
  filter.exclude = &body;

  ShapeCastHit2D hit;
  if (!this->sweepBody(body, displacement, hit, filter) || hit.time >= 1.0f) {
    body.setPosition(body.getPosition() + displacement);
    blocked = Vec2{};
    return true;
  }

  body.setPosition(body.getPosition() + displacement * hit.time);
  blocked = displacement * (1.0f - hit.time);
  if (blocked.length() <= MIN_PUSH_MOTION) {
    blocked = Vec2{};
    return true;
  }

  return false;
}

PhysicsWorld2D::~PhysicsWorld2D() {
  for (PhysicsListener2D *listener : this->listeners) {
    if (listener != nullptr)
      listener->world = nullptr;
  }
}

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
  this->controllers.erase(std::remove(this->controllers.begin(),
                                      this->controllers.end(), controller),
                          this->controllers.end());
  this->markDirty();
}

void PhysicsWorld2D::excludeSupportedBodies(const Body2D &support,
                                            QueryFilter2D &filter) const {
  for (CharacterController2D *controller : this->controllers) {
    if (controller == nullptr || controller->body == nullptr)
      continue;

    if (controller->support == &support)
      filter.extraExcludes.push_back(controller->body);
  }
}

void PhysicsWorld2D::addListener(PhysicsListener2D *listener) {
  if (listener == nullptr)
    return;

  if (std::find(this->listeners.begin(), this->listeners.end(), listener) !=
      this->listeners.end())
    return;
  if (listener->world != nullptr && listener->world != this)
    return;

  listener->world = this;
  this->listeners.push_back(listener);
}

void PhysicsWorld2D::removeListener(PhysicsListener2D *listener) {
  const auto it =
      std::find(this->listeners.begin(), this->listeners.end(), listener);
  if (it == this->listeners.end())
    return;

  listener->world = nullptr;
  this->listeners.erase(it);
}

void PhysicsWorld2D::addContactModifier(ContactModifier2D &modifier) {
  if (std::find(this->contactModifiers.begin(), this->contactModifiers.end(),
                &modifier) == this->contactModifiers.end())
    this->contactModifiers.push_back(&modifier);
}

void PhysicsWorld2D::removeContactModifier(ContactModifier2D &modifier) {
  this->contactModifiers.erase(std::remove(this->contactModifiers.begin(),
                                           this->contactModifiers.end(),
                                           &modifier),
                               this->contactModifiers.end());
}

void PhysicsWorld2D::refreshBroadphase() const {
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

void PhysicsWorld2D::step(float dt) {
  if (dt <= 0.0f)
    return;

  this->contacts.clear();

  for (Body2D *body : this->bodies) {
    if (body != nullptr)
      body->previousTransform = body->transform;
  }

  this->refreshBroadphase();

  for (CharacterController2D *controller : this->controllers) {
    if (controller != nullptr)
      controller->step(dt);
  }

  for (Body2D *body : this->bodies) {
    if (body == nullptr || !body->enabled || body->mode != BodyMode::Dynamic)
      continue;

    const Vec2 gravity = this->gravity * body->gravityScale;
    const Vec2 acceleration = gravity + body->force * body->inverseMass;
    body->velocity += acceleration * dt;

    const float linearFactor =
        1.0f / (1.0f + std::max(body->linearDamping, 0.0f) * dt);
    const float angularFactor =
        1.0f / (1.0f + std::max(body->angularDamping, 0.0f) * dt);
    body->velocity = body->velocity * linearFactor;
    body->angularVelocity *= angularFactor;
    body->force = {};
  }

  for (Body2D *body : this->bodies) {
    if (body == nullptr || !body->enabled ||
        body->mode != BodyMode::Kinematic || body->externallyDriven)
      continue;

    const Vec2 motion = body->velocity * dt;
    if (motion.length() <= MIN_PUSH_MOTION)
      continue;

    if (!body->isPusher()) {
      QueryFilter2D filter;
      filter.exclude = body;
      this->excludeSupportedBodies(*body, filter);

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
      continue;
    }

    Vec2 remaining = motion;
    bool stopped = false;

    for (int iteration = 0;
         iteration < MAX_PUSH_ITERATIONS &&
         remaining.length() > MIN_PUSH_MOTION;
         iteration++) {
      QueryFilter2D filter;
      filter.exclude = body;
      this->excludeSupportedBodies(*body, filter);

      ShapeCastHit2D hit;
      if (!this->sweepBody(*body, remaining, hit, filter)) {
        body->setPosition(body->getPosition() + remaining);
        remaining = Vec2{};
        break;
      }

      body->setPosition(body->getPosition() + remaining * hit.time);
      remaining = remaining * (1.0f - hit.time);

      if (remaining.length() <= MIN_PUSH_MOTION) {
        remaining = Vec2{};
        break;
      }

      Body2D *other = hit.body;
      if (other == nullptr || !other->isPushable()) {
        stopped = true;
        break;
      }

      Vec2 blocked;
      if (this->tryPushBody(*other, remaining, blocked))
        continue;

      if (!other->hasPushBlockedHandler() ||
          !other->handlePushBlocked(blocked, *body)) {
        stopped = true;
        break;
      }
    }

    if (remaining.length() > MIN_PUSH_MOTION)
      stopped = true;

    if (stopped) {
      body->velocity = {};
      body->angularVelocity = 0.0f;
      continue;
    }

    if (body->angularVelocity != 0.0f)
      body->setRotation(body->getRotation() + body->angularVelocity * dt);
  }

  for (CharacterController2D *controller : this->controllers)
    if (controller != nullptr)
      controller->postStep(dt);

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
      if (a.body->mode == BodyMode::Static && b.body->mode == BodyMode::Static)
        continue;
      if (!a.body->filter.collidesWith(b.body->filter))
        continue;

      const Transform2D tb = b.collider->getWorldTransform(b.body->transform);
      if (a.collider->shape == nullptr || b.collider->shape == nullptr)
        continue;

      const std::optional<Manifold2D> manifold =
          collideConvex2D(*a.collider->shape, ta, *b.collider->shape, tb);
      if (!manifold.has_value())
        continue;

      const bool aHasInteractions = !a.collider->getInteractions().empty();
      const bool bHasInteractions = !b.collider->getInteractions().empty();

      if (aHasInteractions || bHasInteractions) {
        const AABB2D aBounds = a.collider->shape->computeAABB(ta);
        const AABB2D bBounds = b.collider->shape->computeAABB(tb);

        CollisionInteractionContext2D context;
        context.normal = manifold->normal;
        context.point = manifold->point;
        context.penetration = manifold->penetration;
        context.sensor = a.collider->sensor || b.collider->sensor;

        if (aHasInteractions &&
            !allowsInteractions(*a.body, *a.collider, b.body, b.collider,
                                aBounds, bBounds, context,
                                &CollisionInteraction2D::allowContact))
          continue;

        context.normal = manifold->normal * -1.0f;

        if (bHasInteractions &&
            !allowsInteractions(*b.body, *b.collider, a.body, a.collider,
                                bBounds, aBounds, context,
                                &CollisionInteraction2D::allowContact))
          continue;
      }

      Contact2D contact;
      contact.a = a.body;
      contact.b = b.body;
      contact.ca = a.collider;
      contact.cb = b.collider;
      contact.normal = manifold->normal;
      contact.point = manifold->point;
      contact.penetration = manifold->penetration;
      contact.friction = std::sqrt(std::max(
          0.0f, a.collider->material.friction * b.collider->material.friction));
      contact.restitution = std::max(a.collider->material.restitution,
                                     b.collider->material.restitution);
      contact.sensor = a.collider->sensor || b.collider->sensor;
      this->contacts.push_back(contact);
    }
  }

  this->modifyContacts(dt);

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
      const Vec2 velocityA = a->velocity + Vec2{-a->angularVelocity * rA.getY(),
                                                a->angularVelocity * rA.getX()};
      const Vec2 velocityB = b->velocity + Vec2{-b->angularVelocity * rB.getY(),
                                                b->angularVelocity * rB.getX()};
      const Vec2 relativeVelocity = velocityB - velocityA;
      const float normalVelocity = Vec2::dot(relativeVelocity, contact.normal);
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
      const float tangentVelocityAlong = Vec2::dot(tangentVelocity, tangent);
      const float tangentMass = invMassA + invMassB;
      if (tangentMass <= 0.0f)
        continue;

      float tangentImpulse = -tangentVelocityAlong / tangentMass;
      const float maxFriction = contact.friction * std::fabs(normalImpulse);
      tangentImpulse = std::clamp(tangentImpulse, -maxFriction, maxFriction);
      const Vec2 frictionImpulse = tangent * tangentImpulse;

      a->velocity -= frictionImpulse * invMassA;
      b->velocity += frictionImpulse * invMassB;
    }
  }

  for (Body2D *body : this->bodies) {
    if (body != nullptr)
      body->integratePosition(dt);
  }
  this->markDirty();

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

    const float penetration = std::max(contact.penetration - slop, 0.0f);
    if (penetration <= 0.0f)
      continue;

    const Vec2 correction =
        contact.normal * (penetration * correctionPercent / sum);
    if (invMassA > 0.0f)
      a->setPosition(a->getPosition() - correction * invMassA);
    if (invMassB > 0.0f)
      b->setPosition(b->getPosition() + correction * invMassB);
  }

  const auto contactKey = [](const Contact2D &contact) {
    const auto a = reinterpret_cast<std::uintptr_t>(contact.ca);
    const auto b = reinterpret_cast<std::uintptr_t>(contact.cb);
    return a < b ? std::make_pair(a, b) : std::make_pair(b, a);
  };

  std::map<std::pair<std::uintptr_t, std::uintptr_t>, Contact2D> current;

  for (const Contact2D &contact : this->contacts) {
    if (contact.a == nullptr || contact.b == nullptr || contact.ca == nullptr ||
        contact.cb == nullptr)
      continue;
    current[contactKey(contact)] = contact;
  }

  auto notify = [this](ContactPhase phase, const Contact2D &contact) {
    const std::vector<PhysicsListener2D *> snapshot = this->listeners;
    for (PhysicsListener2D *listener : snapshot) {
      if (listener == nullptr)
        continue;
      if (std::find(this->listeners.begin(), this->listeners.end(), listener) ==
          this->listeners.end())
        continue;
      if (contact.sensor)
        listener->onTrigger(phase, contact);
      else
        listener->onContact(phase, contact);
    }
  };

  for (const auto &entry : current) {
    const auto it = this->activeContacts.find(entry.first);
    const ContactPhase phase = it == this->activeContacts.end()
                                   ? ContactPhase::Begin
                                   : ContactPhase::Stay;
    notify(phase, entry.second);
  }

  for (const auto &entry : this->activeContacts) {
    if (current.find(entry.first) != current.end())
      continue;
    notify(ContactPhase::End, entry.second);
  }

  this->activeContacts = std::move(current);

  this->refreshBroadphase();
}

void PhysicsWorld2D::modifyContacts(float dt) {
  if (this->contactModifiers.empty())
    return;

  ContactModificationContext2D context;
  context.world = this;
  context.dt = dt;

  for (Contact2D &contact : this->contacts) {
    if (contact.sensor || !contact.enabled)
      continue;

    for (ContactModifier2D *modifier : this->contactModifiers) {
      if (modifier == nullptr)
        continue;

      modifier->modifyContact(contact, context);
      if (!contact.enabled)
        break;
    }
  }

  this->contacts.erase(
      std::remove_if(this->contacts.begin(), this->contacts.end(),
                     [](const Contact2D &contact) { return !contact.enabled; }),
      this->contacts.end());
}

bool PhysicsWorld2D::sweepBody(const Body2D &body, const Vec2 &motion,
                               ShapeCastHit2D &hit,
                               const QueryFilter2D &filter) const {
  this->refreshBroadphase();

  bool found = false;
  float bestTime = 1.0f;

  for (const Collider2D &collider : body.colliders) {
    if (collider.shape == nullptr)
      continue;

    const Transform2D transform = collider.getWorldTransform(body.transform);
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
      if (other.body == nullptr || other.collider == nullptr ||
          !matchesBodyQuery(body, *other.body, *other.collider, filter))
        continue;

      const Transform2D otherTransform =
          other.collider->getWorldTransform(other.body->transform);

      float time = 1.0f;
      Vec2 normal;
      Vec2 point;
      if (!sweepShape2D(*collider.shape, transform, motion,
                        *other.collider->shape, otherTransform, time, normal,
                        point))
        continue;

      if (found && time >= bestTime)
        continue;

      const bool targetHasInteractions =
          !other.collider->getInteractions().empty();
      const bool sourceHasInteractions = !collider.getInteractions().empty();

      if (targetHasInteractions || sourceHasInteractions) {
        const AABB2D otherBounds =
            other.collider->shape->computeAABB(otherTransform);

        CollisionInteractionContext2D context;
        context.motion = motion;
        context.point = point;
        context.time = time;

        if (targetHasInteractions) {
          context.normal = normal;
          context.isSource = false;

          if (!allowsInteractions(*other.body, *other.collider, &body,
                                  &collider, otherBounds, bounds, context,
                                  &CollisionInteraction2D::allowSweep))
            continue;
        }

        if (sourceHasInteractions) {
          context.normal = normal * -1.0f;
          context.isSource = true;

          if (!allowsInteractions(body, collider, other.body, other.collider,
                                  bounds, otherBounds, context,
                                  &CollisionInteraction2D::allowSweep))
            continue;
        }
      }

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
                           const QueryFilter2D &filter) const {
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
    if (other.body == nullptr || other.collider == nullptr ||
        !matchesQuery(*other.body, *other.collider, filter, filter.mask))
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    float time = 1.0f;
    Vec2 normal;
    Vec2 point;
    if (!sweepShape2D(shape, transform, motion, *other.collider->shape,
                      otherTransform, time, normal, point))
      continue;

    if (found && time >= bestTime)
      continue;

    if (!other.collider->getInteractions().empty()) {
      const AABB2D otherBounds =
          other.collider->shape->computeAABB(otherTransform);

      CollisionInteractionContext2D context;
      context.motion = motion;
      context.normal = normal;
      context.point = point;
      context.time = time;

      if (!allowsInteractions(*other.body, *other.collider, nullptr, nullptr,
                              otherBounds, bounds, context,
                              &CollisionInteraction2D::allowSweep))
        continue;
    }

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
                             const QueryFilter2D &filter) const {
  this->refreshBroadphase();

  const Vec2 rayDirection = direction.normalized();
  if (rayDirection.length() <= 0.000001f)
    return false;

  AABB2D bounds{{origin.getX(), origin.getY()}, {origin.getX(), origin.getY()}};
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
    if (other.body == nullptr || other.collider == nullptr ||
        !matchesQuery(*other.body, *other.collider, filter, filter.mask))
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    float distance = 0.0f;
    Vec2 normal;
    if (!other.collider->shape->raycast(otherTransform, origin, rayDirection,
                                        maxDistance, distance, normal))
      continue;

    if (found && distance >= bestDistance)
      continue;

    if (!other.collider->getInteractions().empty()) {
      const AABB2D otherBounds =
          other.collider->shape->computeAABB(otherTransform);

      CollisionInteractionContext2D context;
      context.normal = normal;
      context.point = origin + rayDirection * distance;

      if (!allowsInteractions(*other.body, *other.collider, nullptr, nullptr,
                              otherBounds, bounds, context,
                              &CollisionInteraction2D::allowRaycast))
        continue;
    }

    found = true;
    bestDistance = distance;
    hit.hit = true;
    hit.distance = distance;
    hit.point = origin + rayDirection * distance;
    hit.normal = normal;
    hit.body = other.body;
    hit.collider = other.collider;
  }

  return found;
}

std::vector<OverlapResult2D>
PhysicsWorld2D::overlap(const Shape2D &shape, const Transform2D &transform,
                        const QueryFilter2D &filter) const {
  this->refreshBroadphase();

  std::vector<OverlapResult2D> results;
  const AABB2D bounds = shape.computeAABB(transform);

  std::vector<int> candidates;
  this->broadphase.query(bounds, candidates);

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || other.collider == nullptr ||
        !matchesQuery(*other.body, *other.collider, filter, filter.mask))
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    if (!overlap2D(shape, transform, *other.collider->shape, otherTransform))
      continue;

    if (!other.collider->getInteractions().empty()) {
      const AABB2D otherBounds =
          other.collider->shape->computeAABB(otherTransform);

      CollisionInteractionContext2D context;
      const std::optional<Manifold2D> manifold = collideConvex2D(
          shape, transform, *other.collider->shape, otherTransform);

      if (manifold.has_value()) {
        context.normal = manifold->normal * -1.0f;
        context.point = manifold->point;
        context.penetration = manifold->penetration;
      }

      if (!allowsInteractions(*other.body, *other.collider, nullptr, nullptr,
                              otherBounds, bounds, context,
                              &CollisionInteraction2D::allowOverlap))
        continue;
    }

    results.push_back({other.body, other.collider});
  }

  return results;
}

bool PhysicsWorld2D::isSolidAt(const Vec2 &point,
                               const QueryFilter2D &filter) const {
  this->refreshBroadphase();

  AABB2D bounds{{point.getX(), point.getY()}, {point.getX(), point.getY()}};
  std::vector<int> candidates;
  this->broadphase.query(bounds, candidates);

  for (int id : candidates) {
    if (id < 0 || id >= static_cast<int>(this->colliderRefs.size()))
      continue;

    const ColliderRef &other = this->colliderRefs[id];
    if (other.body == nullptr || other.collider == nullptr ||
        !matchesQuery(*other.body, *other.collider, filter, filter.mask))
      continue;

    const Transform2D otherTransform =
        other.collider->getWorldTransform(other.body->transform);
    if (!other.collider->shape->contains(otherTransform, point))
      continue;

    if (!other.collider->getInteractions().empty()) {
      const AABB2D otherBounds =
          other.collider->shape->computeAABB(otherTransform);

      CollisionInteractionContext2D context;
      context.point = point;

      if (!allowsInteractions(*other.body, *other.collider, nullptr, nullptr,
                              otherBounds, bounds, context,
                              &CollisionInteraction2D::allowPoint))
        continue;
    }

    return true;
  }

  return false;
}

} // namespace celeste::physics
