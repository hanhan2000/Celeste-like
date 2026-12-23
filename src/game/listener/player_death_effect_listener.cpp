#include "game/listener/player_death_effect_listener.h"

#include "game/effect/player_death_effect.h"
#include "game/entity/player/player.h"
#include "game/event/player_dead.h"

namespace celeste::game {

using namespace celeste::event;

PlayerDeathEffectListener::PlayerDeathEffectListener(PlayerDeathEffect &effect)
    : effect(effect) {}

void PlayerDeathEffectListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) {
        this->effect.play(event.getCenter(), event.getPlayer().getDashes());
      }));
}

} // namespace celeste::game
