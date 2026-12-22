#include "game/cutscene/cs00_ending.h"

#include "engine/core/easing.h"
#include "engine/core/time.h"
#include "engine/effect/screen_effects.h"
#include "engine/scene/scene_layer_stack.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/cutscene/bird_tutorial_layer.h"
#include "game/cutscene/prologue_ending_layer.h"
#include "game/effect/hires_snow.h"
#include "game/effect/title_overlay.h"
#include "game/entity/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/player.h"
#include "game/map/room.h"
#include "game/map/level.h"
#include "game/scene/scene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::effect;
using namespace celeste::math;
using namespace celeste::scene;

namespace {

constexpr float SLOW_DOWN_RATE = 2.0f;
constexpr float BIRD_FALL_SPEED = 0.5f;
constexpr float BIRD_START_DELAY = 1.0f;
constexpr float BIRD_LAND_DELAY = 0.5f;
constexpr float BIRD_FLY_DELAY = 0.25f;
constexpr float BIRD_PECK_DELAY = 1.1f;
constexpr float TUTORIAL_DASH_WAIT = 2.0f;
constexpr float BIRD_TUTORIAL_ANCHOR_OFFSET_Y = -16.0f;
constexpr float UI_SCREEN_WIDTH = 1920.0f;

constexpr float ENDING_WAIT_BEFORE_MUSIC = 2.0f;
constexpr float ENDING_WAIT_BEFORE_TEXT = 2.0f;
constexpr float ENDING_DURATION = 4.0f;
constexpr float ENDING_EASE_SPEED = 1.0f / ENDING_DURATION;
constexpr float ENDING_SNOW_FADE_SPEED = 0.5f;
constexpr float ENDING_EFFECT_FADE_SPEED = 0.5f;
constexpr float ENDING_CAMERA_RISE = 3900.0f;
constexpr float ENDING_HOLD_DELAY = 3.0f;
constexpr float ENDING_EXIT_WAIT = 0.4f;
constexpr float ENDING_MUSIC_FADE_OUT = 2.0f;

} // namespace

Cs00Ending::Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
                       Time &time, GameScene &scene)
    : player(player), bird(bird), bridge(bridge), time(time), scene(scene) {}

Cs00Ending::~Cs00Ending() = default;

script::Task Cs00Ending::run() {
  const float gameStep = this->time.getFixedDelta();

  this->player.getInput().setRight(true);
  while (this->time.getTimeScale() > 0.0f) {
    if (this->time.getTimeScale() < 0.5f && this->bridge != nullptr)
      this->bridge->stopCollapseLoop();

    this->time.setTimeScale(std::max(
        0.0f,
        this->time.getTimeScale() - SLOW_DOWN_RATE * this->time.getRealDelta()));
    co_await script::nextFrame();
  }
  this->player.getInput().setRight(false);

  this->player.setFrozen(true);
  this->player.setDirection(Direction::RIGHT);

  co_await script::wait(BIRD_START_DELAY);

  this->bird.setFacingLeft(true);
  this->bird.play(BirdAnimation::Fall);
  this->bird.playSound(BirdSound::In);

  const Vec2 from = this->bird.getPosition();
  const Vec2 to = this->bird.getStartPosition();
  bool flying = false;
  for (float progress = 0.0f; progress < 1.0f;) {
    progress = std::min(
        1.0f, progress + this->time.getRealDelta() * BIRD_FALL_SPEED);
    this->bird.setPosition(from + (to - from) * Easing::quadOut(progress));

    if (!flying && progress > 0.5f) {
      this->bird.play(BirdAnimation::Fly);
      flying = true;
    }

    co_await script::nextFrame();
  }

  this->bird.setPosition(to);
  this->bird.playSound(BirdSound::Land);
  this->bird.play(BirdAnimation::Idle);
  co_await script::wait(BIRD_LAND_DELAY);

  this->bird.play(BirdAnimation::Peck);
  co_await script::wait(BIRD_PECK_DELAY);

  this->bird.play(BirdAnimation::Croak);
  co_await script::waitUntil([this] {
    return this->bird.hasCawed() || this->player.isDead();
  });
  if (this->player.isDead())
    co_return;

  co_await this->runTutorial();
  if (this->player.isDead())
    co_return;

  this->time.setTimeScale(1.0f);
  this->player.setFrozen(false);
  this->player.refillDash();
  this->player.setDashCooldownTimer(0.0f);
  this->player.setDashRefillCooldownTimer(0.0f);

  PlayerInput &input = this->player.getInput();
  input.setRight(true);
  input.setUp(true);
  input.setDashPressed(true);

  co_await script::wait(gameStep * TUTORIAL_DASH_WAIT);
  input.setRight(false);
  input.setUp(false);

  co_await script::wait(BIRD_FLY_DELAY);
  this->bird.startleAndFlyAway();

  co_await script::waitUntil([this] {
    return this->player.isDead() ||
           !this->player.getController().isGrounded();
  });
  co_await script::waitUntil([this] {
    return this->player.isDead() ||
           this->player.getController().isGrounded();
  });
  if (this->player.isDead())
    co_return;

  co_await this->runEndingSequence();
}

script::Task Cs00Ending::runEndingSequence() {
  this->player.setFrozen(true);
  this->player.setDirection(Direction::RIGHT);
  this->player.playAnimation("tired");

  co_await script::wait(ENDING_WAIT_BEFORE_MUSIC);

  AudioDirector *audio = this->scene.getService<AudioDirector>();
  if (audio != nullptr)
    audio->setMusic(MUSIC_PROLOGUE_TITLE_PING, MUSIC_VOLUME, 0.0f,
                    ENDING_MUSIC_FADE_OUT, false);

  co_await script::wait(ENDING_WAIT_BEFORE_TEXT);
  if (this->player.isDead())
    co_return;

  this->startEndingPresentation();

  const Vec2 cameraStart = this->scene.getCameraPosition();
  const float levelTop = static_cast<float>(
      this->scene.getLevel().getCurrentRoom().getAsset().getY());
  float ease = 0.0f;
  float snowAlpha = 1.0f;
  float effectAlpha = 0.0f;

  while (ease < 1.0f) {
    const float delta = this->time.getRealDelta();
    ease = std::min(1.0f, ease + delta * ENDING_EASE_SPEED);
    const float eased = Easing::cubicInOut(ease);

    snowAlpha = std::max(0.0f, snowAlpha - delta * ENDING_SNOW_FADE_SPEED);
    effectAlpha =
        std::min(1.0f, effectAlpha + delta * ENDING_EFFECT_FADE_SPEED);

    this->scene.setBackgroundSnowAlpha(snowAlpha);
    this->scene.setForegroundSnowAlpha(snowAlpha);
    if (this->endingSnow != nullptr)
      this->endingSnow->setAlpha(effectAlpha);
    if (this->endingOverlay != nullptr)
      this->endingOverlay->setAlpha(effectAlpha);
    if (this->endingLayer != nullptr)
      this->endingLayer->setEase(eased);
    this->scene.setCameraOverride(
        {cameraStart.getX(), levelTop - ENDING_CAMERA_RISE * eased});
    if (this->endingEffects != nullptr)
      this->endingEffects->update(delta);

    co_await script::nextFrame();
    if (this->player.isDead())
      co_return;
  }

  this->scene.setBackgroundSnowAlpha(0.0f);
  this->scene.setForegroundSnowAlpha(0.0f);
  if (this->endingSnow != nullptr)
    this->endingSnow->setAlpha(1.0f);
  if (this->endingOverlay != nullptr)
    this->endingOverlay->setAlpha(1.0f);
  if (this->endingLayer != nullptr)
    this->endingLayer->setEase(1.0f);
  this->scene.setCameraOverride(
      {cameraStart.getX(), levelTop - ENDING_CAMERA_RISE});

  for (float hold = 0.0f; hold < ENDING_HOLD_DELAY;) {
    const float delta = this->time.getRealDelta();
    hold += delta;
    if (this->endingEffects != nullptr)
      this->endingEffects->update(delta);

    co_await script::nextFrame();
    if (this->player.isDead())
      co_return;
  }

  this->scene.completeArea();
  co_await script::wait(ENDING_EXIT_WAIT);
}

script::Task Cs00Ending::runTutorial() {
  if (this->scene.getViews().empty())
    co_return;

  const auto &view = this->scene.getViews().front().view2D;
  const Vec2 camera{std::floor(view.position.getX()),
                    std::floor(view.position.getY())};
  const Vec2 anchor =
      (this->bird.getPosition() +
       Vec2{0.0f, BIRD_TUTORIAL_ANCHOR_OFFSET_Y} - camera) *
      (UI_SCREEN_WIDTH / view.size.getX());

  BirdTutorialLayer *layer = nullptr;
  if (!this->scene.getLayers().push([&layer, anchor] {
        auto tutorial = std::make_unique<BirdTutorialLayer>(anchor);
        layer = tutorial.get();
        return tutorial;
      }))
    co_return;

  this->tutorial = layer;
  this->tutorialOpen = true;

  co_await script::waitUntil([this] {
    return this->tutorial->isConfirmed() || this->player.isDead();
  });
  if (this->player.isDead()) {
    this->closeTutorial();
    co_return;
  }

  // 收起动画由教程层自行完成并移除，过场立即继续。
  this->tutorial = nullptr;
  this->tutorialOpen = false;
}

void Cs00Ending::startEndingPresentation() {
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
      })) {
    std::fprintf(stderr, "无法打开序章结束文字层\n");
    return;
  }

  this->endingLayer = layer;
  this->endingLayerOpen = true;
}

void Cs00Ending::stopEndingPresentation() {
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

void Cs00Ending::closeTutorial() {
  if (!this->tutorialOpen)
    return;

  this->scene.getLayers().pop();
  this->tutorialOpen = false;
  this->tutorial = nullptr;
}

void Cs00Ending::onEnd(bool skipped) {
  (void)skipped;

  this->closeTutorial();
  this->stopEndingPresentation();

  this->time.setTimeScale(1.0f);
  this->player.getInput().setRight(false);
  this->player.getInput().setUp(false);

  if (!this->player.isDead()) {
    this->player.setFrozen(false);
    this->player.playAnimation("idle");
  }
}

} // namespace celeste::game
