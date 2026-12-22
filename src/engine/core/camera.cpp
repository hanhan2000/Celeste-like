#include "engine/core/camera.h"
#include "engine/math/vec.h"

#include <algorithm>
#include <cmath>

namespace celeste::core {

using namespace celeste::math;

namespace {

constexpr float CAMERA_FOLLOW_SMOOTHING = 0.01f;

} // namespace

void Camera2D::setViewSize(float width, float height) {
  this->viewSize.setX(width).setY(height);
}

void Camera2D::setBounds(float x, float y, float width, float height) {
  this->boundsX = x;
  this->boundsY = y;
  this->boundsWidth = width;
  this->boundsHeight = height;
}

const Vec2 &Camera2D::getPosition() const { return this->position; }

Vec2 Camera2D::getRenderPosition(float alpha) const {
  const float t = std::clamp(alpha, 0.0f, 1.0f);
  return this->previousPosition +
         (this->position - this->previousPosition) * t;
}

const Vec2 &Camera2D::getViewSize() const { return this->viewSize; }

void Camera2D::snapTo(const Vec2 &focus, const Vec2 &offset) {
  this->cameraTransition.stop();
  this->position = this->getFollowPosition(focus, offset);
  this->previousPosition = this->position;
}

void Camera2D::setPosition(const Vec2 &position) {
  this->cameraTransition.stop();
  this->position = position;
  this->previousPosition = position;
}

Vec2 Camera2D::getFollowPosition(const Vec2 &focus,
                                 const Vec2 &offset) const {
  const Vec2 target = focus + offset;
  float x = target.getX() - this->viewSize.getX() * .5f;
  float y = target.getY() - this->viewSize.getY() * .5f;

  const float maxX = this->boundsX + this->boundsWidth - this->viewSize.getX();
  const float maxY = this->boundsY + this->boundsHeight - this->viewSize.getY();

  if (x < this->boundsX)
    x = this->boundsX;
  if (x > maxX)
    x = maxX;

  if (y < this->boundsY)
    y = this->boundsY;
  if (y > maxY)
    y = maxY;

  return {x, y};
}

void Camera2D::transition(const Vec2 &focus, const Vec2 &offset,
                          float duration) {
  this->cameraTransition.start(this->position,
                               this->getFollowPosition(focus, offset),
                               duration);
}

void Camera2D::update(float frameDelta, const Vec2 &focus,
                      const Vec2 &offset) {
  this->previousPosition = this->position;

  if (!this->cameraTransition.isActive()) {
    const Vec2 target = this->getFollowPosition(focus, offset);
    const float factor =
        1.0f - std::pow(CAMERA_FOLLOW_SMOOTHING, frameDelta);

    this->position += (target - this->position) * factor;
    return;
  }

  this->cameraTransition.update(frameDelta);
  this->position = this->cameraTransition.getPosition();
}

bool Camera2D::isTransitioning() const {
  return this->cameraTransition.isActive();
}

} // namespace celeste::core
