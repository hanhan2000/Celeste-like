#pragma once

#include "engine/render/canvas2d.h"

#include <vector>

class Component {
  friend class Container;

protected:
  /** 父容器 */
  Component *parent;

  /* 名称 */
  const char *name;

  float x = 0.0f, y = 0.0f;
  float width = 0.0f, height = 0.0f;

  Color color{0.0f, 0.0f, 0.0f, 0.0f};

public:
  virtual ~Component() = default;

  Component(float width, float height) {
    this->width = width;
    this->height = height;
  }

  Component(float width, float height, float x, float y)
      : Component(width, height) {
    this->x = x;
    this->y = y;
  }

  Component &setX(float x) {
    this->x = x;
    return *this;
  };

  Component &setY(float y) {
    this->y = y;
    return *this;
  }

  float getX() const { return this->x; }

  float getY() const { return this->y; }

  virtual void draw(Canvas2D &canvas) = 0;
};

/** 容器组件 */
class Container : public Component {
private:
  std::vector<Component *> components;

public:
  Container(int width, int height) : Component(width, height) {}

  void addComponent(Component *component);

  void draw(Canvas2D &canvas) override;
};
