#pragma once

#include "engine/render/texture.h"
#include "game/entity/decorator/decorator.h"

#include <vector>

namespace celeste::game {

class Room;
class Player;
struct EntityData;
class TextureAtlas;

class Strawberry : public Decorator {
private:
  Room &room;
  math::Vec2 position;
  int entityId = -1;
  bool winged = false;
  bool golden = false;
  bool carryGolden = false;
  bool collected = false;
  float time = 0.0f;

  std::vector<render::Subtexture> frames;

  bool overlaps(const Player &player) const;
  void collect(Player &player);

public:
  Strawberry(Room &room, const math::Vec2 &position, int entityId,
             bool winged, bool golden, bool carryGolden,
             const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
