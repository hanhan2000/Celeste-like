#pragma once

#include "engine/core/camera_transition.h"
#include "engine/physics/vec.h"

class Camera {};

class Camera2D : public Camera {
private:
  Vec2 position;
  Vec2 viewSize;

  float boundsX = 0.0f, boundsY = 0.0f;
  float boundsWidth = 0.0f, boundsHeight = 0.0f;

  CameraTransition cameraTransition;

  Vec2 getFollowPosition(const Vec2 &focus, const Vec2 &offset) const;

public:
  void setViewSize(float width, float height);

  void setBounds(float x, float y, float width, float height);

  const Vec2 &getPosition() const;

  const Vec2 &getViewSize() const;

  void snapTo(const Vec2 &focus, const Vec2 &offset);

  void transition(const Vec2 &focus, const Vec2 &offset, float duration);

  void update(float frameDelta, const Vec2 &focus, const Vec2 &offset);

  bool isTransitioning() const;
};

class Camera3D : public Camera {};
