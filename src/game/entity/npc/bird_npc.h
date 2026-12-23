#pragma once

#include "engine/animation/animation_player.h"
#include "engine/entity/entity2d.h"
#include "engine/math/vec.h"
#include "game/map/room_entity.h"

namespace celeste::audio {
class AudioClip;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class Room;
class Player;
struct EntityData;

enum class BirdAnimation { Fall, Fly, Idle, Peck, Croak };

enum class BirdSound { In, Land, Peck, Squawk, Startle };

class BirdNPC : public entity::Entity2D, public RoomEntity {
private:
  Room &room;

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
  BirdNPC(Room &room, const math::Vec2 &position);

  static void spawn(Room &room, const EntityData &data);

  RoomEntityPhase getRoomPhase() const override {
    return RoomEntityPhase::Bird;
  }

  void onRoomUpdate(float dt, Player &) override { this->update(dt); }

  void onRoomVisualUpdate(float dt) override { this->updateVisuals(dt); }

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
