#include "game/listener/player_death_effect_listener.h"

#include "game/entity/player/player.h"
#include "game/event/player_dead.h"

namespace celeste::game {

using namespace celeste::event;

PlayerDeathEffectListener::PlayerDeathEffectListener(asset::AssetScope &assets,
                                                     render::CanvasSpace &space,
                                                     int order)
    : effect(assets, space, order) {}

void PlayerDeathEffectListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) {
        this->effect.play(event.getCenter(), event.getPlayer().getDashes());
      }));
}

void PlayerDeathEffectListener::update(float dt) {
  this->effect.update(dt);
}

} // namespace celeste::game
