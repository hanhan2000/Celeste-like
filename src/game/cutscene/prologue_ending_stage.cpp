#include "game/cutscene/prologue_ending_stage.h"

#include "engine/core/easing.h"
#include "engine/effect/screen_effects.h"
#include "engine/scene/scene_layer_stack.h"
#include "game/cutscene/bird_tutorial_layer.h"
#include "game/cutscene/prologue_ending_layer.h"
#include "game/effect/hires_snow.h"
#include "game/effect/title_overlay.h"
#include "game/entity/npc/bird_npc.h"
#include "game/map/level.h"
#include "game/map/room.h"
#include "game/scene/game/game_scene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::effect;
using namespace celeste::scene;

PrologueEndingStage::PrologueEndingStage(GameScene &scene)
    : scene(scene) {}

PrologueEndingStage::~PrologueEndingStage() = default;

bool PrologueEndingStage::showTutorial(const BirdNPC &bird) {
  if (this->scene.getViews().empty())
    return false;

  const auto &view = this->scene.getViews().front().view2D;
  const math::Vec2 camera{std::floor(view.position.getX()),
                          std::floor(view.position.getY())};
  const math::Vec2 anchor =
      (bird.getPosition() +
       math::Vec2{0.0f, BIRD_TUTORIAL_ANCHOR_OFFSET_Y} - camera) *
      (UI_SCREEN_WIDTH / view.size.getX());

  BirdTutorialLayer *layer = nullptr;
  if (!this->scene.getLayers().push([&layer, anchor] {
        auto tutorial = std::make_unique<BirdTutorialLayer>(anchor);
        layer = tutorial.get();
        return tutorial;
      }))
    return false;

  this->tutorial = layer;
  this->tutorialOpen = true;
  return true;
}

bool PrologueEndingStage::isTutorialConfirmed() const {
  return this->tutorial != nullptr && this->tutorial->isConfirmed();
}

void PrologueEndingStage::detachTutorial() {
  this->tutorial = nullptr;
  this->tutorialOpen = false;
}

void PrologueEndingStage::closeTutorial() {
  if (!this->tutorialOpen)
    return;

  this->scene.getLayers().pop();
  this->tutorialOpen = false;
  this->tutorial = nullptr;
}

void PrologueEndingStage::startEnding() {
  this->endingEffects = std::make_unique<ScreenEffects>(
      this->scene.getUiLayer().getCanvasSpace());
  this->endingSnow =
      this->endingEffects->add<HiresSnow>(this->scene.getAssets());
  this->endingOverlay =
      this->endingEffects->add<TitleOverlay>(this->scene.getAssets());
  if (this->endingSnow != nullptr)
    this->endingSnow->setAlpha(0.0f);
  if (this->endingOverlay != nullptr)
    this->endingOverlay->setAlpha(0.0f);

  PrologueEndingLayer *layer = nullptr;
  if (!this->scene.getLayers().push([&layer] {
        auto created = std::make_unique<PrologueEndingLayer>();
        layer = created.get();
        return created;
      }))
    std::fprintf(stderr, "无法打开序章结束文字层\n");
  else {
    this->endingLayer = layer;
    this->endingLayerOpen = true;
  }

  this->cameraStart = this->scene.getCameraPosition();
  this->levelTop = static_cast<float>(
      this->scene.getLevel().getCurrentRoom().getAsset().getY());
  this->ease = 0.0f;
  this->snowAlpha = 1.0f;
  this->effectAlpha = 0.0f;
}

bool PrologueEndingStage::advanceEnding(float delta) {
  this->ease = std::min(1.0f, this->ease + delta * ENDING_EASE_SPEED);
  const float eased = Easing::cubicInOut(this->ease);

  this->snowAlpha =
      std::max(0.0f, this->snowAlpha - delta * ENDING_SNOW_FADE_SPEED);
  this->effectAlpha =
      std::min(1.0f, this->effectAlpha + delta * ENDING_EFFECT_FADE_SPEED);

  this->scene.setBackgroundSnowAlpha(this->snowAlpha);
  this->scene.setForegroundSnowAlpha(this->snowAlpha);
  if (this->endingSnow != nullptr)
    this->endingSnow->setAlpha(this->effectAlpha);
  if (this->endingOverlay != nullptr)
    this->endingOverlay->setAlpha(this->effectAlpha);
  if (this->endingLayer != nullptr)
    this->endingLayer->setEase(eased);
  this->scene.setCameraOverride(
      {this->cameraStart.getX(),
       this->levelTop - ENDING_CAMERA_RISE * eased});
  if (this->endingEffects != nullptr)
    this->endingEffects->update(delta);

  return this->ease >= 1.0f;
}

void PrologueEndingStage::finishEnding() {
  this->scene.setBackgroundSnowAlpha(0.0f);
  this->scene.setForegroundSnowAlpha(0.0f);
  if (this->endingSnow != nullptr)
    this->endingSnow->setAlpha(1.0f);
  if (this->endingOverlay != nullptr)
    this->endingOverlay->setAlpha(1.0f);
  if (this->endingLayer != nullptr)
    this->endingLayer->setEase(1.0f);
  this->scene.setCameraOverride(
      {this->cameraStart.getX(),
       this->levelTop - ENDING_CAMERA_RISE});
}

void PrologueEndingStage::updateEndingEffects(float delta) {
  if (this->endingEffects != nullptr)
    this->endingEffects->update(delta);
}

void PrologueEndingStage::stop() {
  this->closeTutorial();

  if (this->endingLayerOpen) {
    this->scene.getLayers().remove(this->endingLayer);
    this->endingLayerOpen = false;
    this->endingLayer = nullptr;
  }

  this->endingEffects.reset();
  this->endingSnow = nullptr;
  this->endingOverlay = nullptr;
  this->scene.setBackgroundSnowAlpha(1.0f);
  this->scene.setForegroundSnowAlpha(1.0f);
  this->scene.clearCameraOverride();
}

} // namespace celeste::game
