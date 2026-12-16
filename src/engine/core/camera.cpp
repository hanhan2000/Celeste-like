#include "engine/core/camera.h"
#include "engine/physics/vec.h"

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

const Vec2 &Camera2D::getViewSize() const { return this->viewSize; }

void Camera2D::follow(const Vec2 &target) {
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

  this->position = {x, y};
}
