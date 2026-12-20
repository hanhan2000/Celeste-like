#pragma once

#include "engine/asset/texture.h"
#include "game/entity/decorator/decorator.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;

class Pavement : public Decorator {
private:
  std::vector<asset::Subtexture> tiles;

public:
  Pavement(const math::Vec2 &position, float width, const TextureAtlas &atlas);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
