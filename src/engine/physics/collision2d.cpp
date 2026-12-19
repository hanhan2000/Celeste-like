#include "engine/physics/collision2d.h"

#include "engine/physics/sweep.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace {

constexpr float EPSILON = 0.000001f;

Vec2 rotateVector(const Vec2 &vector, float angle) {
  const float cosine = std::cos(angle);
  const float sine = std::sin(angle);
  return {vector.getX() * cosine - vector.getY() * sine,
          vector.getX() * sine + vector.getY() * cosine};
}

Vec2 supportWorld(const Shape2D &shape, const Transform2D &transform,
                  const Vec2 &direction) {
  const Vec2 localDirection =
      rotateVector(direction, -transform.getRotation());
  const Vec2 localSupport = shape.support(localDirection);
  return transform.getPosition() +
         rotateVector(localSupport, transform.getRotation());
}

Vec2 supportMinkowski(const Shape2D &a, const Transform2D &ta,
                      const Shape2D &b, const Transform2D &tb,
                      const Vec2 &direction) {
  return supportWorld(a, ta, direction) -
         supportWorld(b, tb, direction * -1.0f);
}

struct Gjk2DResult {
  bool overlap = false;
  Vec2 simplex[3];
  int count = 0;
};

Vec2 closestOnSegment(const Vec2 &a, const Vec2 &b, float &t) {
  const Vec2 ab = b - a;
  const float lengthSquared = Vec2::dot(ab, ab);
  if (lengthSquared <= EPSILON)
    t = 0.0f;
  else
    t = std::clamp(Vec2::dot(a * -1.0f, ab) / lengthSquared, 0.0f, 1.0f);

  return a + ab * t;
}

bool originInsideTriangle(const Vec2 &a, const Vec2 &b, const Vec2 &c) {
  const Vec2 ab = b - a;
  const Vec2 ac = c - a;
  const float area = Vec2::cross(ab, ac);
  if (std::fabs(area) <= EPSILON)
    return false;

  const float c1 = Vec2::cross(ab, a * -1.0f);
  const float c2 = Vec2::cross(c - b, b * -1.0f);
  const float c3 = Vec2::cross(a - c, c * -1.0f);

  return (c1 >= -EPSILON && c2 >= -EPSILON && c3 >= -EPSILON) ||
         (c1 <= EPSILON && c2 <= EPSILON && c3 <= EPSILON);
}

Gjk2DResult gjk2D(const Shape2D &a, const Transform2D &ta,
                  const Shape2D &b, const Transform2D &tb) {
  Gjk2DResult result;

  Vec2 direction = tb.getPosition() - ta.getPosition();
  if (direction.length() <= EPSILON)
    direction = {1.0f, 0.0f};

  result.simplex[0] = supportMinkowski(a, ta, b, tb, direction);
  result.count = 1;
  direction = result.simplex[0] * -1.0f;

  for (int iteration = 0; iteration < 64; iteration++) {
    if (direction.length() <= EPSILON)
      break;

    const Vec2 support = supportMinkowski(a, ta, b, tb, direction);
    if (Vec2::dot(support, direction) < -EPSILON)
      return result;

    bool duplicate = false;
    for (int i = 0; i < result.count; i++) {
      if ((result.simplex[i] - support).length() <= EPSILON)
        duplicate = true;
    }

    if (duplicate && result.count > 1)
      return result;

    result.simplex[result.count++] = support;

    if (result.count == 2) {
      float t = 0.0f;
      const Vec2 closest =
          closestOnSegment(result.simplex[0], result.simplex[1], t);
      if (closest.length() <= EPSILON) {
        result.overlap = true;
        return result;
      }

      if (t <= EPSILON) {
        result.simplex[0] = result.simplex[0];
        result.count = 1;
      } else if (t >= 1.0f - EPSILON) {
        result.simplex[0] = result.simplex[1];
        result.count = 1;
      }

      direction = closest * -1.0f;
      if (result.count == 1)
        direction = result.simplex[0] * -1.0f;
      continue;
    }

    if (result.count == 3) {
      if (originInsideTriangle(result.simplex[0], result.simplex[1],
                               result.simplex[2])) {
        result.overlap = true;
        return result;
      }

      float bestDistance = std::numeric_limits<float>::max();
      Vec2 bestClosest;
      int bestEdge = 0;
      float bestT = 0.0f;

      for (int i = 0; i < 3; i++) {
        const Vec2 &p = result.simplex[i];
        const Vec2 &q = result.simplex[(i + 1) % 3];
        float t = 0.0f;
        const Vec2 closest = closestOnSegment(p, q, t);
        const float distance = closest.length();
        if (distance < bestDistance) {
          bestDistance = distance;
          bestClosest = closest;
          bestEdge = i;
          bestT = t;
        }
      }

      if (bestDistance <= EPSILON) {
        result.overlap = true;
        return result;
      }

      const Vec2 &edgeA = result.simplex[bestEdge];
      const Vec2 &edgeB = result.simplex[(bestEdge + 1) % 3];
      if (bestT <= EPSILON) {
        result.simplex[0] = edgeA;
        result.count = 1;
      } else if (bestT >= 1.0f - EPSILON) {
        result.simplex[0] = edgeB;
        result.count = 1;
      } else {
        result.simplex[0] = edgeA;
        result.simplex[1] = edgeB;
        result.count = 2;
      }

      direction = bestClosest * -1.0f;
      if (result.count == 1)
        direction = result.simplex[0] * -1.0f;
    }
  }

  return result;
}

bool epa2D(const Gjk2DResult &gjk, const Shape2D &a, const Transform2D &ta,
           const Shape2D &b, const Transform2D &tb, Vec2 &normal,
           float &penetration) {
  if (gjk.count < 3)
    return false;

  std::vector<Vec2> polygon(gjk.simplex, gjk.simplex + gjk.count);

  float area = 0.0f;
  for (std::size_t i = 0; i < polygon.size(); i++)
    area += Vec2::cross(polygon[i], polygon[(i + 1) % polygon.size()]);

  if (area < 0.0f)
    std::reverse(polygon.begin(), polygon.end());

  for (int iteration = 0; iteration < 64; iteration++) {
    float bestDistance = std::numeric_limits<float>::max();
    int bestEdge = 0;
    Vec2 bestNormal;

    for (std::size_t i = 0; i < polygon.size(); i++) {
      const Vec2 &p = polygon[i];
      const Vec2 &q = polygon[(i + 1) % polygon.size()];
      const Vec2 edge = q - p;
      const Vec2 candidate = Vec2{edge.getY(), -edge.getX()}.normalized();
      const float distance = Vec2::dot(candidate, p);

      if (distance < bestDistance) {
        bestDistance = distance;
        bestNormal = candidate;
        bestEdge = static_cast<int>(i);
      }
    }

    const Vec2 support =
        supportMinkowski(a, ta, b, tb, bestNormal);
    const float advance = Vec2::dot(support, bestNormal) - bestDistance;

    if (advance <= 0.0001f || iteration == 63) {
      normal = bestNormal;
      penetration = std::max(bestDistance, 0.0f);
      return true;
    }

    polygon.insert(polygon.begin() + bestEdge + 1, support);
    if (polygon.size() > 64)
      break;
  }

  return false;
}

} // namespace

void CollisionDispatcher2D::registerPair(std::type_index a,
                                         std::type_index b, CollideFn fn) {
  this->handlers[{a, b}] = [fn](const Shape2D &shapeA, const Transform2D &ta,
                                const Shape2D &shapeB,
                                const Transform2D &tb) {
    return fn(shapeA, ta, shapeB, tb);
  };
}

std::optional<Manifold2D> CollisionDispatcher2D::collide(
    const Shape2D &a, const Transform2D &ta, const Shape2D &b,
    const Transform2D &tb) const {
  const auto handler = this->handlers.find({typeid(a), typeid(b)});
  if (handler != this->handlers.end())
    return handler->second(a, ta, b, tb);

  const auto reversed = this->handlers.find({typeid(b), typeid(a)});
  if (reversed != this->handlers.end()) {
    std::optional<Manifold2D> manifold = reversed->second(b, tb, a, ta);
    if (manifold.has_value())
      manifold->normal = manifold->normal * -1.0f;
    return manifold;
  }

  return collideConvex2D(a, ta, b, tb);
}

std::optional<Manifold2D> collideConvex2D(const Shape2D &a,
                                          const Transform2D &ta,
                                          const Shape2D &b,
                                          const Transform2D &tb) {
  const Gjk2DResult gjk = gjk2D(a, ta, b, tb);
  if (!gjk.overlap)
    return std::nullopt;

  Vec2 normal;
  float penetration = 0.0f;
  if (!epa2D(gjk, a, ta, b, tb, normal, penetration)) {
    normal = tb.getPosition() - ta.getPosition();
    if (normal.length() <= EPSILON)
      normal = {1.0f, 0.0f};
    else
      normal = normal.normalized();
  }

  const AABB2D boundsA = a.computeAABB(ta);
  const AABB2D boundsB = b.computeAABB(tb);
  const Vec2 overlapMin{
      std::max(boundsA.min.getX(), boundsB.min.getX()),
      std::max(boundsA.min.getY(), boundsB.min.getY()),
  };
  const Vec2 overlapMax{
      std::min(boundsA.max.getX(), boundsB.max.getX()),
      std::min(boundsA.max.getY(), boundsB.max.getY()),
  };

  const Vec2 point =
      overlapMax.getX() >= overlapMin.getX() &&
              overlapMax.getY() >= overlapMin.getY()
          ? (overlapMin + overlapMax) * 0.5f
          : (supportWorld(a, ta, normal) +
             supportWorld(b, tb, normal * -1.0f)) *
                0.5f;

  return Manifold2D{normal, point, penetration};
}

bool overlap2D(const Shape2D &a, const Transform2D &ta, const Shape2D &b,
               const Transform2D &tb) {
  return gjk2D(a, ta, b, tb).overlap;
}

bool sweepShape2D(const Shape2D &a, const Transform2D &ta,
                  const Vec2 &motion, const Shape2D &b, const Transform2D &tb,
                  const CollisionDispatcher2D &dispatcher, float &time,
                  Vec2 &normal, Vec2 &point) {
  const BoxShape2D *boxA = dynamic_cast<const BoxShape2D *>(&a);
  const BoxShape2D *boxB = dynamic_cast<const BoxShape2D *>(&b);
  if (boxA != nullptr && boxB != nullptr &&
      std::fabs(ta.getRotation()) <= EPSILON &&
      std::fabs(tb.getRotation()) <= EPSILON) {
    const Vec2 halfA = boxA->getHalfSize();
    const Vec2 halfB = boxB->getHalfSize();
    const SweepHit2D hit =
        sweepAABB(ta.getPosition() - halfA, halfA * 2.0f, motion,
                  tb.getPosition() - halfB, halfB * 2.0f);
    if (!hit.hit)
      return false;

    time = hit.time;
    normal = hit.normal;

    Transform2D moved = ta;
    moved.setPosition(ta.getPosition() + motion * hit.time);
    point = supportWorld(a, moved, normal * -1.0f);
    return true;
  }

  auto collideAt = [&](float t, Manifold2D &manifold) {
    Transform2D moved = ta;
    moved.setPosition(ta.getPosition() + motion * t);
    std::optional<Manifold2D> result = dispatcher.collide(a, moved, b, tb);
    if (!result.has_value())
      return false;
    manifold = *result;
    return true;
  };

  Manifold2D initial;
  if (collideAt(0.0f, initial)) {
    time = 0.0f;
    normal = initial.normal * -1.0f;
    point = initial.point;
    return true;
  }

  const float length = motion.length();
  if (length <= EPSILON)
    return false;

  const float step = std::max(
      0.05f, std::min(a.getBoundingRadius(), b.getBoundingRadius()) * 0.5f);
  const int steps = std::clamp(
      static_cast<int>(std::ceil(length / step)), 1, 256);

  float previous = 0.0f;
  for (int i = 1; i <= steps; i++) {
    const float current = static_cast<float>(i) / static_cast<float>(steps);
    Manifold2D manifold;
    if (!collideAt(current, manifold))
      {
        previous = current;
        continue;
      }

    float low = previous;
    float high = current;
    for (int j = 0; j < 12; j++) {
      const float middle = (low + high) * 0.5f;
      Manifold2D probe;
      if (collideAt(middle, probe))
        high = middle;
      else
        low = middle;
    }

    collideAt(high, manifold);
    time = high;
    normal = manifold.normal * -1.0f;
    point = manifold.point;
    return true;
  }

  return false;
}

bool pointInShape2D(const Shape2D &shape, const Transform2D &transform,
                    const Vec2 &point) {
  const Vec2 local = rotateVector(point - transform.getPosition(),
                                   -transform.getRotation());

  if (const auto *box = dynamic_cast<const BoxShape2D *>(&shape)) {
    const Vec2 half = box->getHalfSize();
    return local.getX() >= -half.getX() && local.getX() < half.getX() &&
           local.getY() >= -half.getY() && local.getY() < half.getY();
  }

  if (const auto *circle = dynamic_cast<const CircleShape2D *>(&shape)) {
    return local.length() <= circle->getRadius();
  }

  if (const auto *capsule = dynamic_cast<const CapsuleShape2D *>(&shape)) {
    const float y = std::clamp(local.getY(), -capsule->getHalfHeight(),
                               capsule->getHalfHeight());
    const Vec2 closest{0.0f, y};
    return (local - closest).length() <= capsule->getRadius();
  }

  if (const auto *polygon = dynamic_cast<const PolygonShape2D *>(&shape)) {
    const auto &vertices = polygon->getVertices();
    if (vertices.size() < 3)
      return false;
    for (std::size_t i = 0; i < vertices.size(); i++) {
      const Vec2 &a = vertices[i];
      const Vec2 &b = vertices[(i + 1) % vertices.size()];
      if (Vec2::cross(b - a, local - a) < -EPSILON)
        return false;
    }
    return true;
  }

  const AABB2D bounds = shape.computeAABB(transform);
  return point.getX() >= bounds.min.getX() && point.getX() <= bounds.max.getX() &&
         point.getY() >= bounds.min.getY() && point.getY() <= bounds.max.getY();
}

bool raycastShape2D(const Shape2D &shape, const Transform2D &transform,
                    const Vec2 &origin, const Vec2 &direction,
                    float maxDistance, float &distance, Vec2 &normal,
                    Vec2 &point) {
  const Vec2 rayDirection = direction.normalized();
  if (rayDirection.length() <= EPSILON)
    return false;

  const Vec2 localOrigin =
      rotateVector(origin - transform.getPosition(), -transform.getRotation());
  const Vec2 localDirection =
      rotateVector(rayDirection, -transform.getRotation());

  auto finish = [&](float t, const Vec2 &localNormal) {
    if (t < 0.0f || t > maxDistance)
      return false;
    distance = t;
    point = origin + rayDirection * t;
    normal = rotateVector(localNormal, transform.getRotation());
    return true;
  };

  if (const auto *box = dynamic_cast<const BoxShape2D *>(&shape)) {
    const Vec2 half = box->getHalfSize();
    float tMin = 0.0f;
    float tMax = maxDistance;
    Vec2 hitNormal{1.0f, 0.0f};

    const float origins[2] = {localOrigin.getX(), localOrigin.getY()};
    const float directions[2] = {localDirection.getX(), localDirection.getY()};
    const float extents[2] = {half.getX(), half.getY()};

    for (int axis = 0; axis < 2; axis++) {
      if (std::fabs(directions[axis]) <= EPSILON) {
        if (std::fabs(origins[axis]) > extents[axis])
          return false;
        continue;
      }

      const float inverse = 1.0f / directions[axis];
      float t1 = (-extents[axis] - origins[axis]) * inverse;
      float t2 = (extents[axis] - origins[axis]) * inverse;
      Vec2 axisNormal = axis == 0 ? Vec2{1.0f, 0.0f} : Vec2{0.0f, 1.0f};
      if (t1 > t2) {
        std::swap(t1, t2);
        axisNormal = axisNormal * -1.0f;
      }

      if (t1 > tMin) {
        tMin = t1;
        hitNormal = axisNormal * -1.0f;
      }

      tMax = std::min(tMax, t2);
      if (tMin > tMax)
        return false;
    }

    return finish(tMin, hitNormal);
  }

  if (const auto *circle = dynamic_cast<const CircleShape2D *>(&shape)) {
    const float radius = circle->getRadius();
    const float b = 2.0f * Vec2::dot(localOrigin, localDirection);
    const float c = Vec2::dot(localOrigin, localOrigin) - radius * radius;
    const float discriminant = b * b - 4.0f * c;
    if (discriminant < 0.0f)
      return false;

    const float root = std::sqrt(discriminant);
    float t = (-b - root) * 0.5f;
    if (t < 0.0f)
      t = (-b + root) * 0.5f;
    if (t < 0.0f)
      return false;

    const Vec2 localPoint = localOrigin + localDirection * t;
    return finish(t, localPoint.normalized());
  }

  const AABB2D bounds = shape.computeAABB(transform);
  const float origins[2] = {origin.getX(), origin.getY()};
  const float directions[2] = {rayDirection.getX(), rayDirection.getY()};
  const float mins[2] = {bounds.min.getX(), bounds.min.getY()};
  const float maxs[2] = {bounds.max.getX(), bounds.max.getY()};
  float tMin = 0.0f;
  float tMax = maxDistance;
  Vec2 hitNormal{1.0f, 0.0f};

  for (int axis = 0; axis < 2; axis++) {
    if (std::fabs(directions[axis]) <= EPSILON) {
      if (origins[axis] < mins[axis] || origins[axis] > maxs[axis])
        return false;
      continue;
    }

    const float inverse = 1.0f / directions[axis];
    float t1 = (mins[axis] - origins[axis]) * inverse;
    float t2 = (maxs[axis] - origins[axis]) * inverse;
    Vec2 axisNormal = axis == 0 ? Vec2{1.0f, 0.0f} : Vec2{0.0f, 1.0f};
    if (t1 > t2) {
      std::swap(t1, t2);
      axisNormal = axisNormal * -1.0f;
    }

    if (t1 > tMin) {
      tMin = t1;
      hitNormal = axisNormal * -1.0f;
    }

    tMax = std::min(tMax, t2);
    if (tMin > tMax)
      return false;
  }

  if (tMin > maxDistance)
    return false;

  distance = tMin;
  point = origin + rayDirection * tMin;
  normal = hitNormal;
  return true;
}
