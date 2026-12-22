#pragma once

#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/physics/one_way_platform_interaction.h"

#include <string>
#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class JumpThru : public Obstacle {
private:
  OneWayPlatformInteraction2D oneWay;

  math::Vec2 position;
  float width = 0.0f;
  std::vector<render::Subtexture> tiles;

public:
  JumpThru(const math::Vec2 &position, float width,
           const std::string &texture, const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &) override {}

  void trigger() override {}

  void update(float) override {}

  void present(float) override {}

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
