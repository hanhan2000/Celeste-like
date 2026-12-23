#pragma once

#include "engine/math/vec.h"
#include "game/asset/autotiler.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/entity/obstacle/platform.h"

#include <random>

namespace celeste::game {

struct EntityData;
class Room;

class SnowWall : public Obstacle, public Platform {
private:
  enum class State { Idle, Shaking, Falling, Fallen };

  static constexpr float SHAKE_DURATION = 1.2f;
  static constexpr float FALL_DURATION = 0.5f;

  State state = State::Idle;

  math::Vec2 start;
  math::Vec2 end;

  float triggerLeft = 0.0f;
  float triggerTop = 0.0f;
  float triggerRight = 0.0f;
  float triggerBottom = 0.0f;

  float shakeTimer = 0.0f;
  float fallTime = 0.0f;
  math::Vec2 lastFallPosition;
  math::Vec2 shakeOffset;
  math::Vec2 renderPosition;

  std::mt19937 random{0};
  Autotiler::TileMap tiles;

  bool playerInTrigger(const physics::Body2D &body) const;

  void startShaking();

  void startFalling();

public:
  SnowWall(const math::Vec2 &start, const math::Vec2 &end, float width,
           float height);

  static void spawn(Room &room, const EntityData &data);

  const physics::Body2D *getSolidBody() const override;
  math::Vec2 getShakeOffset() const override;

  void onAttach() override;

  void checkTrigger(Player &player) override;

  void update(float dt) override;

  void present(float alpha) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
