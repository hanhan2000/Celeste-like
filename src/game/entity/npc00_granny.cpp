#include "game/entity/npc00_granny.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "engine/script/script_asset.h"
#include "game/asset/animation.h"
#include "game/cutscene/cs00_granny.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/npc00_granny_state.h"
#include "game/entity/player.h"
#include "game/map/level.h"
#include "game/render/depth.h"

#include <cmath>
#include <memory>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::event;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::script;

NPC00Granny::NPC00Granny(Level &level, Player &player, Vec2 position)
    : level(level), player(player) {
  this->getTransform().setPosition(position);
}

void NPC00Granny::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  AssetScope &assets = scene->getAssets();
  this->idleAnimation = assets.load<Animation>("animation/granny/idle.json");
  this->laughAnimation = assets.load<Animation>("animation/granny/laugh.json");
  this->airQuotesAnimation =
      assets.load<Animation>("animation/granny/airQuotes.json");
  this->pointCaneAnimation =
      assets.load<Animation>("animation/granny/pointCane.json");

  this->script = assets.load<ScriptAsset>("cutscene/ch0_granny.json");
  this->dialogue = scene->getService<Dialogue>();

  this->hahaha.load(assets);

  this->stateMachine.change(*this, std::make_unique<NPC00GrannyIdleState>());
}

void NPC00Granny::update(float dt) {
  this->stateMachine.update(*this, dt);
  this->updateLaughSound();

  this->hahaha.setEnabled(this->pose == GrannyPose::Laugh);
  this->hahaha.update(dt);

  if (this->talking || this->talked)
    return;
  if (this->script == nullptr || this->dialogue == nullptr)
    return;

  const Player &player = this->player;
  if (!player.getController().isGrounded())
    return;

  const float playerX = player.getFoot().getX();
  const float grannyX = this->getX();
  const Direction facing =
      grannyX >= playerX ? Direction::RIGHT : Direction::LEFT;
  if (player.getDirection() != facing)
    return;

  const float minX = static_cast<float>(this->level.getAsset().getX()) + 96.0f;
  if (playerX < minX || playerX > grannyX + 16.0f)
    return;
  if (std::abs(player.getFoot().getY() - this->getY()) >= 4.0f)
    return;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  if (!scene->playCutscene(std::make_unique<Cs00Granny>(
          *this->script, this->player, *this, *this->dialogue)))
    return;

  this->talking = true;
}

void NPC00Granny::draw(Canvas2D &canvas) {
  const animation::Frame *frame = this->animationPlayer.getCurrentFrame();
  if (frame != nullptr) {
    const Subtexture subtexture = frame->getSubtexture();
    const float x = this->getX() - subtexture.getSourceWidth() * .5f;
    const float y = this->getY() - subtexture.getSourceHeight();
    const int depth = static_cast<int>(GameDepth::NPC);

    if (!this->facingLeft) {
      canvas.draw(subtexture, x, y, Color::WHITE, depth);
    } else {
      const float centerX = std::floor(x + subtexture.getSourceWidth() * .5f);
      canvas.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
      canvas.draw(subtexture, x, y, Color::WHITE, depth);
      canvas.pop();
    }
  }

  this->hahaha.draw(canvas, this->getX(), this->getY());
}

void NPC00Granny::startAnimation(GrannyPose pose,
                                 animation::Animation *animation) {
  this->pose = pose;
  this->currentAnimation = animation;
  this->animationPlayer.play(animation);
}

bool NPC00Granny::updateAnimation(float dt) {
  this->animationPlayer.update(dt);

  if (this->currentAnimation == nullptr || this->currentAnimation->isLoop())
    return false;

  return this->animationPlayer.getElapsed() >=
         this->currentAnimation->getDuration();
}

void NPC00Granny::emitLaughSound(GrannyLaughType type) {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  EventManager *events = scene->getService<EventManager>();
  if (events != nullptr)
    events->emit(GrannyLaughEvent(type));
}

void NPC00Granny::updateLaughSound() {
  const bool laughing = this->pose == GrannyPose::Laugh;
  const bool firstFrame = laughing && this->laughAnimation != nullptr &&
                          this->animationPlayer.getCurrentFrame() ==
                              this->laughAnimation->getFrame(0.0f);

  if (firstFrame && this->laughSfxReady) {
    this->emitLaughSound(this->laughFirstPhrase ? GrannyLaughType::FirstPhrase
                                                : GrannyLaughType::OneHa);
    this->laughSfxReady = false;
  }

  if (!this->laughFirstPhrase && (!laughing || !firstFrame))
    this->laughSfxReady = true;
}

void NPC00Granny::play(GrannyPose pose) {
  if (this->pose == pose)
    return;

  switch (pose) {
  case GrannyPose::Idle:
    this->stateMachine.change(*this, std::make_unique<NPC00GrannyIdleState>());
    return;
  case GrannyPose::Laugh:
    this->stateMachine.change(*this, std::make_unique<NPC00GrannyLaughState>());
    return;
  case GrannyPose::AirQuotes:
    this->stateMachine.change(*this,
                              std::make_unique<NPC00GrannyAirQuotesState>());
    return;
  case GrannyPose::PointCane:
    this->stateMachine.change(*this,
                              std::make_unique<NPC00GrannyPointCaneState>());
    return;
  }
}

void NPC00Granny::setLaughFirstPhrase(bool value) {
  this->laughFirstPhrase = value;
}

void NPC00Granny::facePlayer() {
  this->facingLeft = this->player.getFoot().getX() < this->getX();
}

void NPC00Granny::faceRight() { this->facingLeft = false; }

void NPC00Granny::finishTalking() {
  this->talking = false;
  this->talked = true;
}

} // namespace celeste::game
