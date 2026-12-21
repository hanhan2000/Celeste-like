#pragma once

#include "engine/animation/animation_player.h"
#include "engine/entity/entity2d.h"
#include "engine/entity/state.h"
#include "engine/math/vec.h"
#include "game/effect/granny_hahaha.h"
#include "game/event/granny_laugh.h"

namespace celeste::script {
class ScriptAsset;
}

namespace celeste::game {

class Dialogue;
class Level;
class Player;
class NPC00GrannyIdleState;
class NPC00GrannyLaughState;
class NPC00GrannyAirQuotesState;
class NPC00GrannyPointCaneState;

enum class GrannyPose { Idle, Laugh, AirQuotes, PointCane };

class NPC00Granny : public entity::Entity2D {
  friend class NPC00GrannyIdleState;
  friend class NPC00GrannyLaughState;
  friend class NPC00GrannyAirQuotesState;
  friend class NPC00GrannyPointCaneState;

private:
  Level &level;
  Player &player;

  entity::EntityStateMachine<NPC00Granny> stateMachine;
  animation::AnimationPlayer animationPlayer;

  animation::Animation *idleAnimation = nullptr;
  animation::Animation *laughAnimation = nullptr;
  animation::Animation *airQuotesAnimation = nullptr;
  animation::Animation *pointCaneAnimation = nullptr;
  animation::Animation *currentAnimation = nullptr;

  GrannyHahaha hahaha;

  GrannyPose pose = GrannyPose::Idle;
  bool facingLeft = false;
  bool laughFirstPhrase = false;
  bool laughSfxReady = true;

  script::ScriptAsset *script = nullptr;
  Dialogue *dialogue = nullptr;
  bool talking = false;
  bool talked = false;

  void startAnimation(GrannyPose pose, animation::Animation *animation);

  bool updateAnimation(float dt);

  void emitLaughSound(GrannyLaughType type);

  void updateLaughSound();

public:
  NPC00Granny(Level &level, Player &player, math::Vec2 position);

  void onAttach() override;
  void update(float dt) override;
  void draw(render::Canvas2D &canvas) override;

  void play(GrannyPose pose);
  void setLaughFirstPhrase(bool value);
  void facePlayer();
  void faceRight();
  void finishTalking();
};

} // namespace celeste::game
