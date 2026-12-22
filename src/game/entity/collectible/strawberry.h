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
  math::Vec2 startPosition;
  int entityId = -1;
  bool winged = false;
  bool golden = false;
  bool carryGolden = false;
  bool collected = false;
  float time = 0.0f;
  float collectTime = 0.0f;
  float flapSpeed = 0.0f;
  int lastFlapStep = 0;

  std::vector<render::Subtexture> bodyFrames;
  std::vector<render::Subtexture> wingFrames;

  bool overlaps(const Player &player) const;
  void collect(Player &player);
  int flapStep() const;
  const render::Subtexture *currentFrame() const;

public:
  Strawberry(Room &room, const math::Vec2 &position, int entityId,
             bool winged, bool golden, bool carryGolden,
             const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
