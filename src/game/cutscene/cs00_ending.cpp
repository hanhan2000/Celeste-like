#include "game/cutscene/cs00_ending.h"

#include "engine/core/easing.h"
#include "engine/core/time.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/entity/npc/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/player/player.h"
#include "game/scene/game/game_scene.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;

namespace {

constexpr float SLOW_DOWN_RATE = 2.0f;
constexpr float BIRD_FALL_SPEED = 0.5f;
constexpr float BIRD_START_DELAY = 1.0f;
constexpr float BIRD_LAND_DELAY = 0.5f;
constexpr float BIRD_FLY_DELAY = 0.25f;
constexpr float BIRD_PECK_DELAY = 1.1f;
constexpr float TUTORIAL_DASH_WAIT = 2.0f;

constexpr float ENDING_WAIT_BEFORE_MUSIC = 2.0f;
constexpr float ENDING_WAIT_BEFORE_TEXT = 2.0f;
constexpr float ENDING_HOLD_DELAY = 3.0f;
constexpr float ENDING_EXIT_WAIT = 0.4f;
constexpr float ENDING_MUSIC_FADE_OUT = 2.0f;

} // namespace

Cs00Ending::Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
                       Time &time, GameScene &scene)
    : player(player), bird(bird), bridge(bridge), time(time), scene(scene),
      stage(scene) {}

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
    return this->player.isDead() || !this->player.isOnGround();
  });
  co_await script::waitUntil([this] {
    return this->player.isDead() || this->player.isOnGround();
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

  this->stage.startEnding();
  for (;;) {
    const bool done = this->stage.advanceEnding(this->time.getRealDelta());
    co_await script::nextFrame();
    if (this->player.isDead())
      co_return;
    if (done)
      break;
  }
  this->stage.finishEnding();

  for (float hold = 0.0f; hold < ENDING_HOLD_DELAY;) {
    const float delta = this->time.getRealDelta();
    hold += delta;
    this->stage.updateEndingEffects(delta);

    co_await script::nextFrame();
    if (this->player.isDead())
      co_return;
  }

  this->scene.completeArea();
  co_await script::wait(ENDING_EXIT_WAIT);
}

script::Task Cs00Ending::runTutorial() {
  if (!this->stage.showTutorial(this->bird))
    co_return;

  co_await script::waitUntil([this] {
    return this->stage.isTutorialConfirmed() || this->player.isDead();
  });
  if (this->player.isDead()) {
    this->stage.closeTutorial();
    co_return;
  }

  this->stage.detachTutorial();
}

void Cs00Ending::onEnd(bool skipped) {
  (void)skipped;

  this->stage.stop();

  this->time.setTimeScale(1.0f);
  this->player.getInput().setRight(false);
  this->player.getInput().setUp(false);

  if (!this->player.isDead()) {
    this->player.setFrozen(false);
    this->player.playAnimation("idle");
  }
}

} // namespace celeste::game
