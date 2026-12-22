#pragma once

#include "engine/core/camera_transition.h"
#include "engine/math/vec.h"

namespace celeste::core {

class Camera2D {
private:
  math::Vec2 position;
  math::Vec2 previousPosition;
  math::Vec2 viewSize;

  float boundsX = 0.0f, boundsY = 0.0f;
  float boundsWidth = 0.0f, boundsHeight = 0.0f;

  CameraTransition cameraTransition;

  math::Vec2 getFollowPosition(const math::Vec2 &focus, const math::Vec2 &offset) const;

public:
  void setViewSize(float width, float height);

  void setBounds(float x, float y, float width, float height);

  const math::Vec2 &getPosition() const;

  math::Vec2 getRenderPosition(float alpha) const;

  const math::Vec2 &getViewSize() const;

  void snapTo(const math::Vec2 &focus, const math::Vec2 &offset);

  // 直接设置相机位置，用于过场镜头，不受 bounds 裁剪。
  void setPosition(const math::Vec2 &position);

  void transition(const math::Vec2 &focus, const math::Vec2 &offset, float duration);

  void update(float frameDelta, const math::Vec2 &focus, const math::Vec2 &offset);

  bool isTransitioning() const;
};

} // namespace celeste::core
