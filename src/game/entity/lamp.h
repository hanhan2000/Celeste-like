#pragma once

#include "engine/asset/texture.h"
#include "engine/entity/entity.h"
#include "engine/physics/vec.h"

class TextureAtlas;

class Lamp : public Entity2D {
private:
  Subtexture frame;

public:
  Lamp(const Vec2 &position, bool broken, const TextureAtlas &atlas);

  void draw(Paint &paint) override;
};
