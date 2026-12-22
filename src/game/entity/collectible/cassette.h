#pragma once

#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
class Player;
class Room;
struct EntityData;

class Cassette : public Decorator {
private:
  math::Vec2 position;
  bool collected = false;
  float time = 0.0f;
  std::vector<render::Subtexture> frames;

  bool overlaps(const Player &player) const;

public:
  Cassette(const math::Vec2 &position, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
