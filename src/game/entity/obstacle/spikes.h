#pragma once

#include "engine/physics/physics_defs.h"
#include "engine/render/texture.h"
#include "game/entity/obstacle/obstacle.h"

#include <vector>

namespace celeste::game {

class TextureAtlas;
struct EntityData;
class Room;
class Platform;

class Spikes : public Obstacle {
public:
  enum class Direction { Up, Down, Left, Right };

private:
  Direction direction = Direction::Up;
  math::Vec2 position;
  math::Vec2 renderPosition;
  math::Vec2 platformOffset;
  const Platform *platform = nullptr;
  float size = 0.0f;
  std::vector<render::Subtexture> frames;

  physics::AABB2D getBoundsAt(const math::Vec2 &position) const;
  math::Vec2 currentPosition() const;
  bool riding(const Platform &platform) const;
  bool isActive() const;
  bool hits(const Player &player) const;

public:
  Spikes(const math::Vec2 &position, float size, Direction direction,
         const TextureAtlas &atlas);

  static void spawn(Room &room, const EntityData &data);

  void attachToPlatform(Room &room);

  bool isAttachedTo(const Platform &platform) const;

  void checkTrigger(Player &player) override;

  void trigger() override {}

  void update(float) override {}

  void present(float alpha) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
