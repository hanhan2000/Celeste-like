#pragma once

#include "engine/asset/texture.h"
#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

class TextureAtlas;

class Lamp : public Decorator {
private:
  Subtexture frame;

public:
  Lamp(const Vec2 &position, bool broken, const TextureAtlas &atlas);

  void draw(Canvas2D &canvas) override;
};
