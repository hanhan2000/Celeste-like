#pragma once

#include "engine/animation/animation_player.h"
#include "engine/entity/entity2d.h"
#include "engine/math/vec.h"

namespace celeste::audio {
class AudioClip;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class Level;
class Player;
struct EntityData;

enum class BirdAnimation { Fall, Fly, Idle, Peck, Croak };

enum class BirdSound { In, Land, Peck, Squawk, Startle };

class BirdNPC : public entity::Entity2D {
private:
  Level &level;

  animation::AnimationPlayer animationPlayer;

  animation::Animation *fallAnimation = nullptr;
  animation::Animation *flyAnimation = nullptr;
  animation::Animation *idleAnimation = nullptr;
  animation::Animation *peckAnimation = nullptr;
  animation::Animation *croakAnimation = nullptr;

  audio::AudioClip *inSound = nullptr;
  audio::AudioClip *landSound = nullptr;
  audio::AudioClip *peckSound = nullptr;
  audio::AudioClip *squawkSound = nullptr;
  audio::AudioClip *startleSound = nullptr;

  math::Vec2 startPosition;

  bool facingLeft = true;
  bool triggered = false;
  bool fleeing = false;
  math::Vec2 fleeVelocity;
  int lastFrameIndex = -1;
  bool squawkPlayed = false;
  BirdAnimation currentAnimation = BirdAnimation::Idle;
  float delay = 1.0f;

  void updateDashingTutorial(Player &player);
  void updateFleeing(float dt);
  void updateAnimationEvents();
  void updateAnimationCompletion();

public:
  BirdNPC(Level &level, const math::Vec2 &position);

  static void spawn(Level &level, const EntityData &data);

  void onAttach() override;
  void update(float dt) override;
  void updateVisuals(float dt);
  void draw(render::Canvas2D &canvas) override;

  void play(BirdAnimation animation);
  void playSound(BirdSound sound);
  void startleAndFlyAway();
  void markTriggered();

  bool hasCawed() const { return this->squawkPlayed; }

  void setFacingLeft(bool value) { this->facingLeft = value; }
  void setPosition(const math::Vec2 &position);

  math::Vec2 getPosition() const { return {this->getX(), this->getY()}; }

  const math::Vec2 &getStartPosition() const {
    return this->startPosition;
  }
};

} // namespace celeste::game
