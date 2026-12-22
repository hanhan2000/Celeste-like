#pragma once

namespace celeste::math {

class Vec2 {
private:
  float x = 0.0f;
  float y = 0.0f;

public:
  Vec2() = default;
  Vec2(float x, float y);

  Vec2 operator+(const Vec2 &other) const;
  Vec2 operator-(const Vec2 &other) const;
  Vec2 operator*(float scalar) const;

  Vec2 &operator+=(const Vec2 &other);
  Vec2 &operator-=(const Vec2 &other);

  float getX() const;
  Vec2 &setX(float x);

  float getY() const;
  Vec2 &setY(float y);

  float length() const;
  Vec2 normalized() const;

  static float dot(const Vec2 &a, const Vec2 &b);
  static float cross(const Vec2 &a, const Vec2 &b);
};

struct Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;

  Vec3() = default;
  Vec3(float x, float y, float z);

  Vec3 operator+(const Vec3 &other) const;
  Vec3 operator-(const Vec3 &other) const;
  Vec3 operator-() const;
  Vec3 operator*(float scalar) const;

  Vec3 &operator+=(const Vec3 &other);
  Vec3 &operator-=(const Vec3 &other);

  float length() const;
  Vec3 normalized() const;

  static float dot(const Vec3 &a, const Vec3 &b);
  static Vec3 cross(const Vec3 &a, const Vec3 &b);
};

Vec3 operator*(float scalar, const Vec3 &vector);

struct Vec4 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 0.0f;

  Vec4() = default;
  Vec4(float x, float y, float z, float w)
      : x(x), y(y), z(z), w(w) {}
};

} // namespace celeste::math
