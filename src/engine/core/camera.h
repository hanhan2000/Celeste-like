#pragma once

#include "engine/physics/vec.h"

class Camera {};

class Camera2D : public Camera {
private:
  Vec2 position;
  Vec2 viewSize;

  float boundsX = 0.0f, boundsY = 0.0f;
  float boundsWidth = 0.0f, boundsHeight = 0.0f;

public:
  void setViewSize(float width, float height);

  void setBounds(float x, float y, float width, float height);

  const Vec2 &getPosition() const;

  const Vec2 &getViewSize() const;

  void follow(const Vec2 &target);
};

class Camera3D : public Camera {};
