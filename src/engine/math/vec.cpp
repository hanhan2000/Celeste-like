#include "engine/math/vec.h"

#include <cmath>

namespace celeste::math {

Vec2::Vec2(float x, float y) : x(x), y(y) {}

Vec2 Vec2::operator+(const Vec2 &other) const {
  return {this->x + other.x, this->y + other.y};
}

Vec2 Vec2::operator-(const Vec2 &other) const {
  return {this->x - other.x, this->y - other.y};
}

Vec2 Vec2::operator*(float scalar) const {
  return {this->x * scalar, this->y * scalar};
}

Vec2 &Vec2::operator+=(const Vec2 &other) {
  this->x += other.x;
  this->y += other.y;
  return *this;
}

Vec2 &Vec2::operator-=(const Vec2 &other) {
  this->x -= other.x;
  this->y -= other.y;
  return *this;
}

float Vec2::getX() const { return this->x; }

Vec2 &Vec2::setX(float x) {
  this->x = x;
  return *this;
}

float Vec2::getY() const { return this->y; }

Vec2 &Vec2::setY(float y) {
  this->y = y;
  return *this;
}

float Vec2::length() const {
  return std::sqrt(this->x * this->x + this->y * this->y);
}

Vec2 Vec2::normalized() const {
  const float length = this->length();
  if (length <= 0.000001f)
    return {};

  return {this->x / length, this->y / length};
}

float Vec2::dot(const Vec2 &a, const Vec2 &b) {
  return a.x * b.x + a.y * b.y;
}

float Vec2::cross(const Vec2 &a, const Vec2 &b) {
  return a.x * b.y - a.y * b.x;
}

Vec3::Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

Vec3 Vec3::operator+(const Vec3 &other) const {
  return {this->x + other.x, this->y + other.y, this->z + other.z};
}

Vec3 Vec3::operator-(const Vec3 &other) const {
  return {this->x - other.x, this->y - other.y, this->z - other.z};
}

Vec3 Vec3::operator-() const { return {-this->x, -this->y, -this->z}; }

Vec3 Vec3::operator*(float scalar) const {
  return {this->x * scalar, this->y * scalar, this->z * scalar};
}

Vec3 &Vec3::operator+=(const Vec3 &other) {
  this->x += other.x;
  this->y += other.y;
  this->z += other.z;
  return *this;
}

Vec3 &Vec3::operator-=(const Vec3 &other) {
  this->x -= other.x;
  this->y -= other.y;
  this->z -= other.z;
  return *this;
}

float Vec3::length() const {
  return std::sqrt(this->x * this->x + this->y * this->y + this->z * this->z);
}

Vec3 Vec3::normalized() const {
  const float length = this->length();
  if (length <= 0.000001f)
    return {};

  return {this->x / length, this->y / length, this->z / length};
}

float Vec3::dot(const Vec3 &a, const Vec3 &b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Vec3::cross(const Vec3 &a, const Vec3 &b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
}

Vec3 operator*(float scalar, const Vec3 &vector) {
  return vector * scalar;
}

} // namespace celeste::math
