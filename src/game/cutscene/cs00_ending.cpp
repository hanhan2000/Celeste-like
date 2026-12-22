#include "game/cutscene/cs00_ending.h"

#include "engine/core/easing.h"
#include "engine/core/time.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_layer_stack.h"
#include "game/cutscene/bird_tutorial_layer.h"
#include "game/entity/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/player.h"

#include <algorithm>
#include <memory>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::scene;

namespace {

constexpr float SLOW_DOWN_RATE = 2.0f;
constexpr float BIRD_FALL_SPEED = 0.5f;
constexpr float BIRD_START_DELAY = 1.0f;
constexpr float BIRD_LAND_DELAY = 0.5f;
constexpr float BIRD_PECK_DELAY = 1.1f;
constexpr float TUTORIAL_DASH_WAIT = 2.0f;

} // namespace

Cs00Ending::Cs00Ending(Player &player, BirdNPC &bird, Bridge *bridge,
                       Time &time)
    : player(player), bird(bird), bridge(bridge), time(time),
      scene(player.getScene()) {}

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

  co_await script::waitUntil([this] {
    return this->player.isDead() ||
           !this->player.getController().isGrounded();
  });
  co_await script::waitUntil([this] {
    return this->player.isDead() ||
           this->player.getController().isGrounded();
  });
}

script::Task Cs00Ending::runTutorial() {
  if (this->scene == nullptr)
    co_return;

  BirdTutorialLayer *layer = nullptr;
  if (!this->scene->getLayers().push([&layer] {
        auto tutorial = std::make_unique<BirdTutorialLayer>();
        layer = tutorial.get();
        return tutorial;
      }))
    co_return;

  this->tutorial = layer;
  this->tutorialOpen = true;

  co_await script::waitUntil([this] {
    return this->tutorial->isConfirmed() || this->player.isDead();
  });
  this->closeTutorial();
}

void Cs00Ending::closeTutorial() {
  if (!this->tutorialOpen)
    return;

  if (this->scene != nullptr)
    this->scene->getLayers().pop();

  this->tutorialOpen = false;
  this->tutorial = nullptr;
}

void Cs00Ending::onEnd(bool skipped) {
  (void)skipped;

  this->closeTutorial();

  this->time.setTimeScale(1.0f);
  this->player.getInput().setRight(false);
  this->player.getInput().setUp(false);

  if (!this->player.isDead())
    this->player.setFrozen(false);
}

} // namespace celeste::game
