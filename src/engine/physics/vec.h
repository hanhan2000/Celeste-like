#pragma once

#include <cmath>
class Vec2 {
private:
  float x = 0.0f;
  float y = 0.0f;

public:
  Vec2() = default;

  Vec2(float x, float y) : x(x), y(y) {}

  Vec2 operator+(const Vec2 &other) const {
    return {this->x + other.x, this->y + other.y};
  };

  Vec2 operator-(const Vec2 &other) const {
    return {this->x - other.x, this->y - other.y};
  }

  Vec2 operator*(const float scalar) const {
    return {this->x * scalar, this->y * scalar};
  }

  Vec2 &operator+=(const Vec2 &other) {
    this->x += other.x;
    this->y += other.y;
    return *this;
  }

  Vec2 &operator-=(const Vec2 &other) {
    this->x -= other.x;
    this->y -= other.y;
    return *this;
  }

  float getX() const { return this->x; }
  Vec2 &setX(float x) {
    this->x = x;
    return *this;
  }

  float getY() const { return this->y; }
  Vec2 &setY(float y) {
    this->y = y;
    return *this;
  }

  float length() const {
    return std::sqrt(this->x * this->x + this->y * this->y);
  }
};

class Vec3 {
private:
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};
