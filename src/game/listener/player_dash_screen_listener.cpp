#include "game/listener/player_dash_screen_listener.h"

#include "engine/render/camera_shake.h"
#include "game/entity/player/player.h"
#include "game/event/player_dash.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"

namespace celeste::game {

using namespace celeste::event;

namespace {

constexpr float DASH_SHAKE_SECONDS = 0.2f;

} // namespace

PlayerDashScreenListener::PlayerDashScreenListener(Player &player,
                                                   render::CameraShake &shake)
    : player(player), shake(shake) {}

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
  this->shake.directionalShake(event.getDirection(), DASH_SHAKE_SECONDS);
  this->wave.add(this->player.getCenter());
}

void PlayerDashScreenListener::onPlayerDead(const PlayerDeadEvent &) {
  this->wave.clear();
}

void PlayerDashScreenListener::onPlayerRespawn(const PlayerRespawnEvent &) {
  this->wave.clear();
}

void PlayerDashScreenListener::update(float dt) { this->wave.update(dt); }

void PlayerDashScreenListener::fillBursts(
    std::vector<render::ScreenDistortionBurst> &out) const {
  this->wave.fillBursts(out);
}

} // namespace celeste::game
