#include "game/listener/player_death_transition_listener.h"

#include "engine/effect/screen_effects.h"
#include "game/effect/curtain_effect.h"
#include "game/effect/player_death_effect.h"
#include "game/entity/player.h"
#include "game/event/player_dead.h"
#include "game/map/level.h"

namespace celeste::game {

using namespace celeste::event;

namespace {

constexpr float DEATH_WAIT_RATIO = 0.65f;

} // namespace

PlayerDeathTransitionListener::PlayerDeathTransitionListener(
    asset::AssetScope &assets, effect::ScreenEffects &screenEffects,
    input::InputRouter &inputRouter, float screenWidth, float screenHeight)
    : assets(assets), screenEffects(screenEffects), inputRouter(inputRouter),
      screenWidth(screenWidth), screenHeight(screenHeight) {}

void PlayerDeathTransitionListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) {
        if (!this->task.isDone())
          return;

        this->inputBarrier.emplace(this->inputRouter.barrier());
        this->task = this->run(event.getPlayer(), event.getLevel());
      }));
}

script::Task PlayerDeathTransitionListener::run(Player &player, Level &level) {
  co_await script::wait(PlayerDeathEffect::DURATION * DEATH_WAIT_RATIO);

  auto *out = this->screenEffects.add<CurtainEffect>(
      this->assets, this->screenWidth, this->screenHeight, false);

  if (out != nullptr) {
    co_await script::waitUntil([out] { return out->isFinished(); });
    this->screenEffects.remove(*out);
  }

  player.respawn(level.getRespawnPoint());

  auto *in = this->screenEffects.add<CurtainEffect>(
      this->assets, this->screenWidth, this->screenHeight, true);

  if (in != nullptr) {
    co_await script::waitUntil([in] { return in->isFinished(); });
    this->screenEffects.remove(*in);
  }

  co_return;
}

void PlayerDeathTransitionListener::update(float dt) {
  if (this->task.isDone())
    return;

  this->task.update(dt);

  if (this->task.isDone())
    this->inputBarrier.reset();
}

} // namespace celeste::game
