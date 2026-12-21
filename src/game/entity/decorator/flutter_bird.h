#pragma once

#include "engine/animation/animation_player.h"
#include "engine/math/vec.h"
#include "engine/render/color.h"
#include "game/entity/decorator/decorator.h"

#include <random>

namespace celeste::game {

struct EntityData;
class Level;
class Player;

class FlutterBird : public Decorator {
private:
  enum class State { Idle, Delayed, Takeoff, Fling, Gone };

  Level &level;

  animation::AnimationPlayer animationPlayer;
  animation::Animation *flyAnimation = nullptr;

  std::mt19937 random;
  render::Color color = render::Color::WHITE;

  State state = State::Idle;

  math::Vec2 start;
  math::Vec2 previousPosition;
  math::Vec2 renderPosition;

  float hopDelay = 0.0f;
  float hopTime = 0.0f;
  bool hopping = false;
  math::Vec2 hopFrom;
  math::Vec2 hopTo;

  float flyDelay = 0.0f;
  int flyDirection = 0;
  float takeoffTime = 0.0f;
  math::Vec2 takeoffFrom;
  math::Vec2 takeoffTo;
  math::Vec2 velocity;
  float alertTimer = 0.0f;

  float scaleX = 1.0f;
  float scaleY = 1.0f;

  float randomFloat(float max);

  void updateScale(float dt);

  void updateIdle(float dt, const Player *player);

  void startFlyAway();

  void updateTakeoff(float dt);

  void updateFling(float dt);

  void alertNearbyBirds();

  void flyAway(int direction, float delay);

public:
  FlutterBird(Level &level, const math::Vec2 &position);

  static void spawn(Level &level, const EntityData &data);

  void onAttach() override;

  void update(float dt) override;

  void present(float alpha);

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
