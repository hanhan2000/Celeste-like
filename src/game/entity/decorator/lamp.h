#pragma once

#include "engine/asset/texture.h"
#include "engine/math/vec.h"
#include "game/entity/decorator/decorator.h"

namespace celeste::game {

class TextureAtlas;

class Lamp : public Decorator {
private:
  asset::Subtexture frame;

public:
  Lamp(const math::Vec2 &position, bool broken, const TextureAtlas &atlas);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
