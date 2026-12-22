#pragma once

#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Spring : public Obstacle {
private:
  math::Vec2 position;
  bool playerCanUse = true;

  std::vector<render::Subtexture> frames;
  float bounceTimer = -1.0f;

  bool hits(const Player &player) const;

public:
  Spring(const math::Vec2 &position, bool playerCanUse,
         const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float dt) override;

  void present(float) override {}

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
