#include "game/listener/player_death_transition_listener.h"

#include "engine/effect/screen_effects.h"
#include "game/effect/curtain_effect.h"
#include "game/effect/player_death_effect.h"
#include "game/entity/player/player.h"
#include "game/event/player_dead.h"
#include "game/map/room.h"
#include "game/map/level.h"

namespace celeste::game {

using namespace celeste::event;

namespace {

constexpr float DEATH_WAIT_RATIO = 0.65f;

} // namespace

PlayerDeathTransitionListener::PlayerDeathTransitionListener(
    asset::AssetScope &assets, effect::ScreenEffects &screenEffects,
    input::InputRouter &inputRouter, Level &level,
    script::TaskRunner &taskRunner)
    : assets(assets), screenEffects(screenEffects), inputRouter(inputRouter),
      level(level), taskRunner(taskRunner) {}

PlayerDeathTransitionListener::~PlayerDeathTransitionListener() {
  this->tasks.cancelAll();
}

void PlayerDeathTransitionListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) {
        if (!this->task.isDone())
          return;

        this->inputBarrier.emplace(this->inputRouter.barrier());
        this->task =
            this->tasks.start(this->taskRunner, this->run(event.getPlayer()));
      }));
}

script::Task PlayerDeathTransitionListener::run(Player &player) {
  co_await script::waitFixed(PlayerDeathEffect::DURATION * DEATH_WAIT_RATIO);

  auto *out = this->screenEffects.add<CurtainEffect>(
      this->assets, false);

  if (out != nullptr) {
    co_await script::waitUntilFixed([out] { return out->isFinished(); });
    this->screenEffects.remove(*out);
  }

  Room &room = this->level.getCurrentRoom();
  this->level.reloadCurrentRoom();
  player.respawn(room.getRespawnPoint());

  auto *in = this->screenEffects.add<CurtainEffect>(
      this->assets, true);

  if (in != nullptr) {
    co_await script::waitUntilFixed([in] { return in->isFinished(); });
    this->screenEffects.remove(*in);
  }

  this->inputBarrier.reset();
  co_return;
}

} // namespace celeste::game
