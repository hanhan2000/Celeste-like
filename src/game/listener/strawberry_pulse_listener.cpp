#include "game/listener/strawberry_pulse_listener.h"

#include "game/effect/strawberry_pulse.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"
#include "game/event/strawberry_pulse.h"

namespace celeste::game {

using namespace celeste::event;

StrawberryPulseListener::StrawberryPulseListener(StrawberryPulse &effect)
    : effect(effect) {}

void StrawberryPulseListener::subscribe(EventManager &events) {
  this->subscriptions.clear();

  this->subscriptions.push_back(events.subscribe<StrawberryPulseEvent>(
      [this](const StrawberryPulseEvent &event) {
        this->onStrawberryPulse(event);
      }));
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) { this->onPlayerDead(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerRespawnEvent>(
      [this](const PlayerRespawnEvent &event) {
        this->onPlayerRespawn(event);
      }));
}

void StrawberryPulseListener::onStrawberryPulse(
    const StrawberryPulseEvent &event) {
  this->effect.play(event.getPosition(), event.getAlpha());
}

void StrawberryPulseListener::onPlayerDead(const PlayerDeadEvent &) {
  this->effect.clear();
}

void StrawberryPulseListener::onPlayerRespawn(const PlayerRespawnEvent &) {
  this->effect.clear();
}

} // namespace celeste::game
