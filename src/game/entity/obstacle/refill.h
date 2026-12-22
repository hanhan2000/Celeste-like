#pragma once

#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Refill : public Obstacle {
private:
  math::Vec2 position;
  bool twoDashes = false;
  bool oneUse = false;
  bool hidden = false;
  float respawnTimer = 0.0f;
  float time = 0.0f;
  std::vector<render::Subtexture> frames;

  bool hits(const Player &player) const;

public:
  Refill(const math::Vec2 &position, bool twoDashes, bool oneUse,
         const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float dt) override;

  void present(float) override {}

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
