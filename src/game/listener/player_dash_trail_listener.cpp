#include "game/listener/player_dash_trail_listener.h"

#include "game/effect/player_dash_trail.h"
#include "game/event/player_dash.h"
#include "game/event/player_dead.h"

namespace celeste::game {

using namespace celeste::event;

PlayerDashTrailListener::PlayerDashTrailListener(PlayerDashTrail &effect)
    : effect(effect) {}

void PlayerDashTrailListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) { this->onPlayerDead(event); }));
}

void PlayerDashTrailListener::onPlayerDash(const PlayerDashEvent &event) {
  this->effect.onDash(event.isDashB());
}

void PlayerDashTrailListener::onPlayerDead(const PlayerDeadEvent &) {
  this->effect.onDead();
}

} // namespace celeste::game
