#pragma once

#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;

class Spikes : public Obstacle {
public:
  enum class Direction { Up, Down, Left, Right };

private:
  Direction direction = Direction::Up;
  math::Vec2 position;
  float size = 0.0f;
  std::vector<render::Subtexture> frames;

  bool hits(const Player &player) const;

public:
  Spikes(const math::Vec2 &position, float size, Direction direction,
         const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float) override {}

  void present(float) override {}

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
