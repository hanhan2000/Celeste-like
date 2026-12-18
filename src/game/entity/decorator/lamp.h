#pragma once

#include "engine/asset/texture.h"
#include "engine/physics/vec.h"
#include "game/entity/decorator/decorator.h"

class TextureAtlas;

class Lamp : public Decorator {
private:
  Subtexture frame;

public:
  Lamp(const Vec2 &position, bool broken, const TextureAtlas &atlas);

  void draw(Paint &paint) override;
};
