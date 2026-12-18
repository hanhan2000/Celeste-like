#pragma once

#include "engine/physics/vec.h"

class Collider2D {
private:
  Vec2 offset;
  Vec2 size;

public:
  Collider2D();

  explicit Collider2D(const Vec2 &size);

  Collider2D(const Vec2 &offset, const Vec2 &size);

  const Vec2 &getOffset() const;
  void setOffset(const Vec2 &offset);

  const Vec2 &getSize() const;
  void setSize(const Vec2 &size);

  static bool overlaps(const Collider2D &a, const Vec2 &aPosition,
                       const Collider2D &b, const Vec2 &bPosition);
};
