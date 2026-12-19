#include "engine/physics/collision3d.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <vector>

namespace {

constexpr float EPSILON = 0.000001f;

Vec3 supportWorld(const Shape3D &shape, const Transform3D &transform,
                  const Vec3 &direction) {
  const Vec3 localDirection =
      transform.getRotation().conjugate().rotate(direction);
  const Vec3 localSupport = shape.support(localDirection);
  return transform.getPosition() +
         transform.getRotation().rotate(localSupport);
}

Vec3 supportMinkowski(const Shape3D &a, const Transform3D &ta,
                      const Shape3D &b, const Transform3D &tb,
                      const Vec3 &direction) {
  return supportWorld(a, ta, direction) -
         supportWorld(b, tb, direction * -1.0f);
}

struct Gjk3DResult {
  bool overlap = false;
  Vec3 simplex[4];
  int count = 0;
};

Vec3 closestOnSegment(const Vec3 &a, const Vec3 &b, float &t) {
  const Vec3 ab = b - a;
  const float lengthSquared = Vec3::dot(ab, ab);
  if (lengthSquared <= EPSILON)
    t = 0.0f;
  else
    t = std::clamp(Vec3::dot(a * -1.0f, ab) / lengthSquared, 0.0f, 1.0f);

  return a + ab * t;
}

Vec3 closestOnTriangle(const Vec3 &a, const Vec3 &b, const Vec3 &c,
                       bool &inside) {
  const Vec3 ab = b - a;
  const Vec3 ac = c - a;
  const Vec3 normal = Vec3::cross(ab, ac);
  const float normalLengthSquared = Vec3::dot(normal, normal);

  if (normalLengthSquared > EPSILON) {
    const Vec3 projected =
        normal * (Vec3::dot(normal, a) / normalLengthSquared);

    const Vec3 v0 = b - a;
    const Vec3 v1 = c - a;
    const Vec3 v2 = projected - a;
    const float d00 = Vec3::dot(v0, v0);
    const float d01 = Vec3::dot(v0, v1);
    const float d11 = Vec3::dot(v1, v1);
    const float d20 = Vec3::dot(v2, v0);
    const float d21 = Vec3::dot(v2, v1);
    const float denominator = d00 * d11 - d01 * d01;

    if (std::fabs(denominator) > EPSILON) {
      const float v = (d11 * d20 - d01 * d21) / denominator;
      const float w = (d00 * d21 - d01 * d20) / denominator;
      if (v >= -EPSILON && w >= -EPSILON && v + w <= 1.0f + EPSILON) {
        inside = true;
        return projected;
      }
    }
  }

  inside = false;
  float bestDistance = std::numeric_limits<float>::max();
  Vec3 best;

  const Vec3 *vertices[3] = {&a, &b, &c};
  const Vec3 *next[3] = {&b, &c, &a};
  for (int i = 0; i < 3; i++) {
    float edgeT = 0.0f;
    const Vec3 edgePoint = closestOnSegment(*vertices[i], *next[i], edgeT);
    const float distance = edgePoint.length();
    if (distance < bestDistance) {
      bestDistance = distance;
      best = edgePoint;
    }
  }

  return best;
}

bool originInsideTetrahedron(const Vec3 &a, const Vec3 &b, const Vec3 &c,
                             const Vec3 &d) {
  const Vec3 ab = b - a;
  const Vec3 ac = c - a;
  const Vec3 ad = d - a;
  const Vec3 ao = a * -1.0f;
  const float determinant = Vec3::dot(ab, Vec3::cross(ac, ad));
  if (std::fabs(determinant) <= EPSILON)
    return false;

  const float u = Vec3::dot(ao, Vec3::cross(ac, ad)) / determinant;
  const float v = Vec3::dot(ab, Vec3::cross(ao, ad)) / determinant;
  const float w = Vec3::dot(ab, Vec3::cross(ac, ao)) / determinant;

  return u >= -EPSILON && v >= -EPSILON && w >= -EPSILON &&
         u + v + w <= 1.0f + EPSILON;
}

Gjk3DResult gjk3D(const Shape3D &a, const Transform3D &ta,
                  const Shape3D &b, const Transform3D &tb) {
  Gjk3DResult result;

  Vec3 direction = tb.getPosition() - ta.getPosition();
  if (direction.length() <= EPSILON)
    direction = {1.0f, 0.0f, 0.0f};

  result.simplex[0] = supportMinkowski(a, ta, b, tb, direction);
  result.count = 1;
  direction = result.simplex[0] * -1.0f;

  for (int iteration = 0; iteration < 64; iteration++) {
    if (direction.length() <= EPSILON)
      break;

    const Vec3 support = supportMinkowski(a, ta, b, tb, direction);
    if (Vec3::dot(support, direction) < -EPSILON)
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
      const Vec3 closest =
          closestOnSegment(result.simplex[0], result.simplex[1], t);
      if (closest.length() <= EPSILON) {
        result.overlap = true;
        return result;
      }

      if (t <= EPSILON) {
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
      bool inside = false;
      const Vec3 closest = closestOnTriangle(
          result.simplex[0], result.simplex[1], result.simplex[2], inside);
      if (closest.length() <= EPSILON) {
        result.overlap = true;
        return result;
      }

      if (inside) {
        direction = closest * -1.0f;
        continue;
      }

      float bestDistance = std::numeric_limits<float>::max();
      int bestEdge = -1;
      float bestT = 0.0f;
      for (int i = 0; i < 3; i++) {
        float t = 0.0f;
        const Vec3 candidate = closestOnSegment(
            result.simplex[i], result.simplex[(i + 1) % 3], t);
        const float distance = candidate.length();
        if (distance < bestDistance) {
          bestDistance = distance;
          bestEdge = i;
          bestT = t;
        }
      }

      if (bestDistance <= EPSILON) {
        result.overlap = true;
        return result;
      }

      const Vec3 &edgeA = result.simplex[bestEdge];
      const Vec3 &edgeB = result.simplex[(bestEdge + 1) % 3];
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

      direction = result.simplex[0] * -1.0f;
      if (result.count == 2) {
        float t = 0.0f;
        const Vec3 closestSegment =
            closestOnSegment(result.simplex[0], result.simplex[1], t);
        direction = closestSegment * -1.0f;
      }
      continue;
    }

    if (result.count == 4) {
      if (originInsideTetrahedron(result.simplex[0], result.simplex[1],
                                  result.simplex[2], result.simplex[3])) {
        result.overlap = true;
        return result;
      }

      const int faces[4][3] = {
          {0, 1, 2}, {0, 3, 1}, {0, 2, 3}, {1, 3, 2},
      };
      float bestDistance = std::numeric_limits<float>::max();
      Vec3 bestPoint;
      int bestFace = 0;

      for (int i = 0; i < 4; i++) {
        bool inside = false;
        const Vec3 candidate = closestOnTriangle(
            result.simplex[faces[i][0]], result.simplex[faces[i][1]],
            result.simplex[faces[i][2]], inside);
        const float distance = candidate.length();
        if (distance < bestDistance) {
          bestDistance = distance;
          bestPoint = candidate;
          bestFace = i;
        }
      }

      if (bestDistance <= EPSILON) {
        result.overlap = true;
        return result;
      }

      const Vec3 v0 = result.simplex[faces[bestFace][0]];
      const Vec3 v1 = result.simplex[faces[bestFace][1]];
      const Vec3 v2 = result.simplex[faces[bestFace][2]];
      result.simplex[0] = v0;
      result.simplex[1] = v1;
      result.simplex[2] = v2;
      result.count = 3;
      direction = bestPoint * -1.0f;
    }
  }

  return result;
}

struct EpaFace {
  int a = 0;
  int b = 0;
  int c = 0;
  Vec3 normal;
  float distance = 0.0f;
};

bool addEpaFace(std::vector<Vec3> &vertices, std::vector<EpaFace> &faces,
                int a, int b, int c) {
  Vec3 normal = Vec3::cross(vertices[b] - vertices[a], vertices[c] - vertices[a]);
  const float length = normal.length();
  if (length <= EPSILON)
    return false;

  normal = normal * (1.0f / length);
  if (Vec3::dot(normal, vertices[a]) < 0.0f) {
    std::swap(b, c);
    normal = normal * -1.0f;
  }

  EpaFace face;
  face.a = a;
  face.b = b;
  face.c = c;
  face.normal = normal;
  face.distance = Vec3::dot(normal, vertices[a]);
  faces.push_back(face);
  return true;
}

bool epa3D(const Gjk3DResult &gjk, const Shape3D &a, const Transform3D &ta,
           const Shape3D &b, const Transform3D &tb, Vec3 &normal,
           float &penetration) {
  std::vector<Vec3> vertices;
  std::vector<EpaFace> faces;

  if (gjk.count == 4) {
    vertices = {gjk.simplex[0], gjk.simplex[1], gjk.simplex[2],
                gjk.simplex[3]};
    addEpaFace(vertices, faces, 0, 1, 2);
    addEpaFace(vertices, faces, 0, 3, 1);
    addEpaFace(vertices, faces, 0, 2, 3);
    addEpaFace(vertices, faces, 1, 3, 2);
  } else if (gjk.count == 3) {
    const Vec3 &va = gjk.simplex[0];
    const Vec3 &vb = gjk.simplex[1];
    const Vec3 &vc = gjk.simplex[2];
    Vec3 planeNormal =
        Vec3::cross(vb - va, vc - va).normalized();
    if (planeNormal.length() <= EPSILON)
      return false;

    const Vec3 plus =
        supportMinkowski(a, ta, b, tb, planeNormal);
    const Vec3 minus =
        supportMinkowski(a, ta, b, tb, planeNormal * -1.0f);

    vertices = {va, vb, vc, plus, minus};
    const int edges[3][2] = {{0, 1}, {1, 2}, {2, 0}};
    for (const auto &edge : edges) {
      addEpaFace(vertices, faces, edge[0], edge[1], 3);
      addEpaFace(vertices, faces, edge[1], edge[0], 4);
    }
  } else {
    return false;
  }

  if (faces.size() < 4)
    return false;

  for (int iteration = 0; iteration < 64; iteration++) {
    int bestFace = -1;
    float bestDistance = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < faces.size(); i++) {
      if (faces[i].distance < bestDistance) {
        bestDistance = faces[i].distance;
        bestFace = static_cast<int>(i);
      }
    }

    if (bestFace < 0)
      return false;

    const EpaFace face = faces[bestFace];
    const Vec3 support =
        supportMinkowski(a, ta, b, tb, face.normal);
    const float advance = Vec3::dot(support, face.normal) - face.distance;

    if (advance <= 0.0001f || iteration == 63) {
      normal = face.normal;
      penetration = std::max(face.distance, 0.0f);
      return true;
    }

    const int newIndex = static_cast<int>(vertices.size());
    vertices.push_back(support);

    std::map<std::pair<int, int>, int> edgeCounts;
    std::vector<std::pair<int, int>> horizonEdges;

    for (std::size_t i = 0; i < faces.size(); i++) {
      const EpaFace &current = faces[i];
      const float visibility =
          Vec3::dot(support - vertices[current.a], current.normal);
      if (visibility <= 0.0001f)
        continue;

      const int edges[3][2] = {
          {current.a, current.b},
          {current.b, current.c},
          {current.c, current.a},
      };
      for (const auto &edge : edges) {
        const std::pair<int, int> key =
            std::minmax(edge[0], edge[1]);
        if (edgeCounts[key]++ == 0)
          horizonEdges.push_back({edge[0], edge[1]});
      }
    }

    std::map<std::pair<int, int>, int> horizonCount;
    for (const auto &edge : horizonEdges)
      horizonCount[std::minmax(edge.first, edge.second)]++;

    std::vector<EpaFace> nextFaces;
    for (const EpaFace &current : faces) {
      if (Vec3::dot(support - vertices[current.a], current.normal) > 0.0001f)
        continue;
      nextFaces.push_back(current);
    }

    for (const auto &entry : horizonCount) {
      if (entry.second != 1)
        continue;
      const auto &edge = entry.first;
      addEpaFace(vertices, nextFaces, edge.first, edge.second, newIndex);
    }

    if (nextFaces.size() == faces.size())
      return false;

    faces.swap(nextFaces);
  }

  return false;
}

} // namespace

void CollisionDispatcher3D::registerPair(std::type_index a,
                                         std::type_index b, CollideFn fn) {
  this->handlers[{a, b}] = [fn](const Shape3D &shapeA, const Transform3D &ta,
                                const Shape3D &shapeB,
                                const Transform3D &tb) {
    return fn(shapeA, ta, shapeB, tb);
  };
}

std::optional<Manifold3D> CollisionDispatcher3D::collide(
    const Shape3D &a, const Transform3D &ta, const Shape3D &b,
    const Transform3D &tb) const {
  const auto handler = this->handlers.find({typeid(a), typeid(b)});
  if (handler != this->handlers.end())
    return handler->second(a, ta, b, tb);

  const auto reversed = this->handlers.find({typeid(b), typeid(a)});
  if (reversed != this->handlers.end()) {
    std::optional<Manifold3D> manifold = reversed->second(b, tb, a, ta);
    if (manifold.has_value())
      manifold->normal = manifold->normal * -1.0f;
    return manifold;
  }

  return collideConvex3D(a, ta, b, tb);
}

std::optional<Manifold3D> collideConvex3D(const Shape3D &a,
                                          const Transform3D &ta,
                                          const Shape3D &b,
                                          const Transform3D &tb) {
  const Gjk3DResult gjk = gjk3D(a, ta, b, tb);
  if (!gjk.overlap)
    return std::nullopt;

  Vec3 normal;
  float penetration = 0.0f;
  if (!epa3D(gjk, a, ta, b, tb, normal, penetration)) {
    normal = tb.getPosition() - ta.getPosition();
    if (normal.length() <= EPSILON)
      normal = {1.0f, 0.0f, 0.0f};
    else
      normal = normal.normalized();
  }

  const AABB3D boundsA = a.computeAABB(ta);
  const AABB3D boundsB = b.computeAABB(tb);
  const Vec3 overlapMin{
      std::max(boundsA.min.x, boundsB.min.x),
      std::max(boundsA.min.y, boundsB.min.y),
      std::max(boundsA.min.z, boundsB.min.z),
  };
  const Vec3 overlapMax{
      std::min(boundsA.max.x, boundsB.max.x),
      std::min(boundsA.max.y, boundsB.max.y),
      std::min(boundsA.max.z, boundsB.max.z),
  };

  const Vec3 point =
      overlapMax.x >= overlapMin.x && overlapMax.y >= overlapMin.y &&
              overlapMax.z >= overlapMin.z
          ? (overlapMin + overlapMax) * 0.5f
          : (supportWorld(a, ta, normal) +
             supportWorld(b, tb, normal * -1.0f)) *
                0.5f;

  return Manifold3D{normal, point, penetration};
}

bool overlap3D(const Shape3D &a, const Transform3D &ta, const Shape3D &b,
               const Transform3D &tb) {
  return gjk3D(a, ta, b, tb).overlap;
}

bool sweepShape3D(const Shape3D &a, const Transform3D &ta,
                  const Vec3 &motion, const Shape3D &b, const Transform3D &tb,
                  const CollisionDispatcher3D &dispatcher, float &time,
                  Vec3 &normal, Vec3 &point) {
  auto collideAt = [&](float t, Manifold3D &manifold) {
    Transform3D moved = ta;
    moved.setPosition(ta.getPosition() + motion * t);
    std::optional<Manifold3D> result = dispatcher.collide(a, moved, b, tb);
    if (!result.has_value())
      return false;
    manifold = *result;
    return true;
  };

  Manifold3D initial;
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
    Manifold3D manifold;
    if (!collideAt(current, manifold)) {
      previous = current;
      continue;
    }

    float low = previous;
    float high = current;
    for (int j = 0; j < 12; j++) {
      const float middle = (low + high) * 0.5f;
      Manifold3D probe;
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

bool pointInShape3D(const Shape3D &shape, const Transform3D &transform,
                    const Vec3 &point) {
  const Vec3 local = transform.getRotation().conjugate().rotate(
      point - transform.getPosition());

  if (const auto *box = dynamic_cast<const BoxShape3D *>(&shape)) {
    const Vec3 half = box->getHalfExtents();
    return local.x >= -half.x && local.x < half.x &&
           local.y >= -half.y && local.y < half.y &&
           local.z >= -half.z && local.z < half.z;
  }

  if (const auto *sphere = dynamic_cast<const SphereShape3D *>(&shape))
    return local.length() <= sphere->getRadius();

  if (const auto *capsule = dynamic_cast<const CapsuleShape3D *>(&shape)) {
    const float y = std::clamp(local.y, -capsule->getHalfHeight(),
                               capsule->getHalfHeight());
    const Vec3 closest{0.0f, y, 0.0f};
    return (local - closest).length() <= capsule->getRadius();
  }

  const AABB3D bounds = shape.computeAABB(transform);
  return point.x >= bounds.min.x && point.x <= bounds.max.x &&
         point.y >= bounds.min.y && point.y <= bounds.max.y &&
         point.z >= bounds.min.z && point.z <= bounds.max.z;
}

bool raycastShape3D(const Shape3D &shape, const Transform3D &transform,
                    const Vec3 &origin, const Vec3 &direction,
                    float maxDistance, float &distance, Vec3 &normal,
                    Vec3 &point) {
  const Vec3 rayDirection = direction.normalized();
  if (rayDirection.length() <= EPSILON)
    return false;

  const Vec3 localOrigin = transform.getRotation().conjugate().rotate(
      origin - transform.getPosition());
  const Vec3 localDirection =
      transform.getRotation().conjugate().rotate(rayDirection);

  auto finish = [&](float t, const Vec3 &localNormal) {
    if (t < 0.0f || t > maxDistance)
      return false;
    distance = t;
    point = origin + rayDirection * t;
    normal = transform.getRotation().rotate(localNormal);
    return true;
  };

  if (const auto *box = dynamic_cast<const BoxShape3D *>(&shape)) {
    const Vec3 half = box->getHalfExtents();
    const float origins[3] = {localOrigin.x, localOrigin.y, localOrigin.z};
    const float directions[3] = {localDirection.x, localDirection.y,
                                 localDirection.z};
    const float extents[3] = {half.x, half.y, half.z};
    float tMin = 0.0f;
    float tMax = maxDistance;
    Vec3 hitNormal{1.0f, 0.0f, 0.0f};

    for (int axis = 0; axis < 3; axis++) {
      if (std::fabs(directions[axis]) <= EPSILON) {
        if (std::fabs(origins[axis]) > extents[axis])
          return false;
        continue;
      }

      const float inverse = 1.0f / directions[axis];
      float t1 = (-extents[axis] - origins[axis]) * inverse;
      float t2 = (extents[axis] - origins[axis]) * inverse;
      Vec3 axisNormal{0.0f, 0.0f, 0.0f};
      if (axis == 0)
        axisNormal = {1.0f, 0.0f, 0.0f};
      else if (axis == 1)
        axisNormal = {0.0f, 1.0f, 0.0f};
      else
        axisNormal = {0.0f, 0.0f, 1.0f};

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

  if (const auto *sphere = dynamic_cast<const SphereShape3D *>(&shape)) {
    const float radius = sphere->getRadius();
    const float b = 2.0f * Vec3::dot(localOrigin, localDirection);
    const float c = Vec3::dot(localOrigin, localOrigin) - radius * radius;
    const float discriminant = b * b - 4.0f * c;
    if (discriminant < 0.0f)
      return false;

    const float root = std::sqrt(discriminant);
    float t = (-b - root) * 0.5f;
    if (t < 0.0f)
      t = (-b + root) * 0.5f;
    if (t < 0.0f)
      return false;

    const Vec3 localPoint = localOrigin + localDirection * t;
    return finish(t, localPoint.normalized());
  }

  const AABB3D bounds = shape.computeAABB(transform);
  const float origins[3] = {origin.x, origin.y, origin.z};
  const float directions[3] = {rayDirection.x, rayDirection.y, rayDirection.z};
  const float mins[3] = {bounds.min.x, bounds.min.y, bounds.min.z};
  const float maxs[3] = {bounds.max.x, bounds.max.y, bounds.max.z};
  float tMin = 0.0f;
  float tMax = maxDistance;
  Vec3 hitNormal{1.0f, 0.0f, 0.0f};

  for (int axis = 0; axis < 3; axis++) {
    if (std::fabs(directions[axis]) <= EPSILON) {
      if (origins[axis] < mins[axis] || origins[axis] > maxs[axis])
        return false;
      continue;
    }

    const float inverse = 1.0f / directions[axis];
    float t1 = (mins[axis] - origins[axis]) * inverse;
    float t2 = (maxs[axis] - origins[axis]) * inverse;
    Vec3 axisNormal{0.0f, 0.0f, 0.0f};
    if (axis == 0)
      axisNormal = {1.0f, 0.0f, 0.0f};
    else if (axis == 1)
      axisNormal = {0.0f, 1.0f, 0.0f};
    else
      axisNormal = {0.0f, 0.0f, 1.0f};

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
