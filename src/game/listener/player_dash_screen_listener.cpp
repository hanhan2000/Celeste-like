#include "game/listener/player_dash_screen_listener.h"

#include "game/effect/player_dash_screen.h"
#include "game/entity/player/player.h"
#include "game/event/player_dash.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"

namespace celeste::game {

using namespace celeste::event;

PlayerDashScreenListener::PlayerDashScreenListener(Player &player,
                                                   PlayerDashScreen &effect)
    : player(player), effect(effect) {}

void PlayerDashScreenListener::subscribe(EventManager &events) {
  this->subscriptions.clear();

  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) { this->onPlayerDead(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerRespawnEvent>(
      [this](const PlayerRespawnEvent &event) { this->onPlayerRespawn(event); }));
}

void PlayerDashScreenListener::onPlayerDash(const PlayerDashEvent &event) {
  this->effect.onDash(this->player.getCenter(), event.getDirection());
}

void PlayerDashScreenListener::onPlayerDead(const PlayerDeadEvent &) {
  this->effect.clear();
}

void PlayerDashScreenListener::onPlayerRespawn(const PlayerRespawnEvent &) {
  this->effect.clear();
}

} // namespace celeste::game
