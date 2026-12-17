#include "engine/physics/collider.h"

Collider2D::Collider2D() = default;

Collider2D::Collider2D(const Vec2 &size) : size(size) {}

Collider2D::Collider2D(const Vec2 &offset, const Vec2 &size)
    : offset(offset), size(size) {}

const Vec2 &Collider2D::getOffset() const { return this->offset; }

void Collider2D::setOffset(const Vec2 &offset) { this->offset = offset; }

const Vec2 &Collider2D::getSize() const { return this->size; }

void Collider2D::setSize(const Vec2 &size) { this->size = size; }

bool Collider2D::overlaps(const Collider2D &a, const Vec2 &aPosition,
                          const Collider2D &b, const Vec2 &bPosition) {
  const Vec2 aMin = aPosition + a.getOffset();
  const Vec2 aMax = aMin + a.getSize();
  const Vec2 bMin = bPosition + b.getOffset();
  const Vec2 bMax = bMin + b.getSize();

  return aMin.getX() < bMax.getX() && aMax.getX() > bMin.getX() &&
         aMin.getY() < bMax.getY() && aMax.getY() > bMin.getY();
}
