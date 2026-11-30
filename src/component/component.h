#include "../render/renderer.h"
#include "../render/texture.h"
#include <bits/types/wint_t.h>

class Component {
protected:
  /* 名称 */
  const char *name;

  float x, y;
  float width, height;

  float r, g, b, a;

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

  virtual void draw(Renderer *renderer) const = 0;
};

class TextureComponent : public Component {
private:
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

  void draw(Renderer *renderer) const override;
};
