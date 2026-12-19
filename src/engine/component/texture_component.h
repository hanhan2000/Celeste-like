#pragma once

#include "component.h"

#include "engine/asset/texture.h"
#include "engine/render/canvas2d.h"

class TextureComponent : public Component {
protected:
  Texture *texture;

public:
  TextureComponent(float width, float height, Texture *texture)
      : Component(width, height), texture(texture) {}

  TextureComponent(float width, float height, Texture *texture, float x,
                   float y)
      : Component(width, height, x, y), texture(texture) {}

  void draw(Canvas2D &canvas) override;
};
