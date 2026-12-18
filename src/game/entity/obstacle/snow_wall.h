#pragma once

#include "engine/physics/vec.h"
#include "game/asset/autotiler.h"
#include "game/entity/obstacle/obstacle.h"

#include <random>

class ParticleManager;
class ParticlePresets;

class SnowWall : public Obstacle {
private:
  enum class State { Idle, Shaking, Falling, Fallen };

  static constexpr float SHAKE_DURATION = 1.2f;
  static constexpr float FALL_DURATION = 0.5f;

  ParticleManager *particles = nullptr;
  ParticlePresets *presets = nullptr;

  State state = State::Idle;

  Vec2 start;
  Vec2 end;

  float triggerLeft = 0.0f;
  float triggerTop = 0.0f;
  float triggerRight = 0.0f;
  float triggerBottom = 0.0f;

  float shakeTimer = 0.0f;
  float fallTime = 0.0f;
  Vec2 lastFallPosition;
  Vec2 shakeOffset;
  Vec2 renderPosition;

  std::mt19937 random{0};
  Autotiler::TileMap tiles;

  bool playerInTrigger(const Body2D &body) const;

  void startFalling();

  void emitFallParticles();

  void emitLandParticles();

public:
  SnowWall(const Vec2 &start, const Vec2 &end, float width, float height);

  void onAttach() override;

  void checkTrigger(Player &player) override;

  void trigger() override;

  void update(float dt) override;

  void present(float alpha) override;

  void draw(Paint &paint) override;
};
