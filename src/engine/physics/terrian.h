#pragma once

class Terrian {
public:
  virtual ~Terrian() = default;
};

class Terrian2D {
public:
  virtual bool isSolidRect(float x, float y, float width,
                           float height) const = 0;
};

class Terrian3D {};
