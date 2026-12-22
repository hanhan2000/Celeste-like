#include "game/listener/strawberry_pulse_listener.h"

#include "engine/render/post_process.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"
#include "game/event/strawberry_pulse.h"

namespace celeste::game {

using namespace celeste::event;
using namespace celeste::render;

namespace {

constexpr float STRAWBERRY_PULSE_DURATION = 0.6f;
constexpr float STRAWBERRY_PULSE_RADIUS_FROM = 4.0f;
constexpr float STRAWBERRY_PULSE_RADIUS_TO = 28.0f;

} // namespace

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
  this->bursts.add(event.getPosition(), STRAWBERRY_PULSE_DURATION,
                   STRAWBERRY_PULSE_RADIUS_FROM,
                   STRAWBERRY_PULSE_RADIUS_TO, event.getAlpha());
}

void StrawberryPulseListener::onPlayerDead(const PlayerDeadEvent &) {
  this->bursts.clear();
}

void StrawberryPulseListener::onPlayerRespawn(const PlayerRespawnEvent &) {
  this->bursts.clear();
}

void StrawberryPulseListener::update(float dt) { this->bursts.update(dt); }

void StrawberryPulseListener::appendBursts(
    std::vector<ScreenDistortionBurst> &out) const {
  this->bursts.appendBursts(out);
}

} // namespace celeste::game
