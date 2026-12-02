#pragma once

#include "../render/texture.h"

#include "../render/renderer.h"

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

  float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;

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

  virtual void draw(Renderer *renderer) = 0;
};

/** 容器组件 */
class Container : public Component {
private:
  std::vector<Component *> components;

public:
  Container(int width, int height) : Component(width, height) {}

  void addComponent(Component *component);
};

class TextureComponent : public Component {
protected:
  Texture *texture;

public:
  TextureComponent(float width, float height, Texture *texture)
      : Component(width, height) {
    this->texture = texture;
  }

  TextureComponent(float width, float height, Texture *texture, float x,
                   float y)
      : Component(width, height, x, y) {
    this->texture = texture;
  }

  void draw(Renderer *renderer) override;
};
