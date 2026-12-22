#pragma once

#include "engine/math/vec.h"

#include <cstdint>
#include <vector>

namespace celeste::physics {

class Body2D;
class Collider2D;
class Body3D;
class Collider3D;

struct QueryFilter2D {
  uint32_t mask = 0xFFFFFFFFu;
  const Body2D *exclude = nullptr;
  std::vector<const Body2D *> extraExcludes;
  bool includeSensors = false;
};

struct QueryFilter3D {
  uint32_t mask = 0xFFFFFFFFu;
  const Body3D *exclude = nullptr;
  bool includeSensors = false;
};

struct RaycastHit2D {
  bool hit = false;
  float distance = 0.0f;
  math::Vec2 point;
  math::Vec2 normal;
  Body2D *body = nullptr;
  Collider2D *collider = nullptr;
};

struct RaycastHit3D {
  bool hit = false;
  float distance = 0.0f;
  math::Vec3 point;
  math::Vec3 normal;
  Body3D *body = nullptr;
  Collider3D *collider = nullptr;
};

struct ShapeCastHit2D {
  bool hit = false;
  float time = 1.0f;
  math::Vec2 point;
  math::Vec2 normal;
  Body2D *body = nullptr;
  Collider2D *collider = nullptr;
};

struct ShapeCastHit3D {
  bool hit = false;
  float time = 1.0f;
  math::Vec3 point;
  math::Vec3 normal;
  Body3D *body = nullptr;
  Collider3D *collider = nullptr;
};

struct OverlapResult2D {
  Body2D *body = nullptr;
  Collider2D *collider = nullptr;
};

struct OverlapResult3D {
  Body3D *body = nullptr;
  Collider3D *collider = nullptr;
};

} // namespace celeste::physics
