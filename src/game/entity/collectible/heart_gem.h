#pragma once

#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
class Player;

class HeartGem : public Decorator {
private:
  math::Vec2 position;
  bool collected = false;
  float time = 0.0f;
  std::vector<render::Subtexture> frames;

  bool overlaps(const Player &player) const;

public:
  HeartGem(const math::Vec2 &position, const TextureAtlas &atlas);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
