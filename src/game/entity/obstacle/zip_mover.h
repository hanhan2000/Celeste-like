#pragma once

#include "engine/render/texture.h"
#include "game/entity/obstacle/solid_block.h"

#include <array>
#include <vector>

namespace celeste::game {

class TextureAtlas;
class Room;
struct EntityData;

class ZipMover : public SolidBlock {
private:
  enum class State {
    Idle,
    MovingToTarget,
    WaitingAtTarget,
    MovingToStart,
    WaitingAtStart,
  };

  State state = State::Idle;
  Player *player = nullptr;

  math::Vec2 startPosition;
  math::Vec2 targetPosition;
  math::Vec2 currentPosition;

  float progress = 0.0f;
  float waitTimer = 0.0f;
  float elapsed = 0.0f;

  std::array<render::Subtexture, 9> edges;
  std::vector<render::Subtexture> cogs;
  std::array<render::Subtexture, 4> lights;

  static float sineIn(float t);
  bool isRider(const Player &rider) const;
  void moveTo(const math::Vec2 &position, bool carryRider);

public:
  ZipMover(const math::Vec2 &position, const math::Vec2 &target,
           float width, float height);

  static void spawn(Room &room, const EntityData &data);

  void onAttach() override;

  void checkTrigger(Player &player) override;

  void update(float dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
