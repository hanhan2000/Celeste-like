#include "game/listener/player_dash_trail_listener.h"

#include "game/entity/player/player.h"
#include "game/event/player_dash.h"
#include "game/event/player_dead.h"

namespace celeste::game {

using namespace celeste::event;
using namespace celeste::render;

PlayerDashTrailListener::PlayerDashTrailListener(Player &player,
                                                 CanvasSpace &space, int order)
    : player(player), effect(space, order) {}

void PlayerDashTrailListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDashEvent>(
      [this](const PlayerDashEvent &event) { this->onPlayerDash(event); }));
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) { this->onPlayerDead(event); }));
}

void PlayerDashTrailListener::onPlayerDash(const PlayerDashEvent &event) {
  this->pendingFirst = true;
  this->pendingSecond = false;
  this->dashB = event.isDashB();
}

void PlayerDashTrailListener::onPlayerDead(const PlayerDeadEvent &) {
  this->pendingFirst = false;
  this->pendingSecond = false;
  this->effect.clear();
}

void PlayerDashTrailListener::update(float dt) {
  this->effect.update(dt);

  if (this->pendingFirst) {
    this->pendingFirst = false;
    this->capture();
    this->pendingSecond = true;
    this->secondDelay = PlayerDashTrailListener::SECOND_DELAY;
    return;
  }

  if (!this->pendingSecond)
    return;

  this->secondDelay -= dt;
  if (this->secondDelay > 0.0f)
    return;

  this->pendingSecond = false;
  this->capture();
}

void PlayerDashTrailListener::capture() {
  if (this->player.isDead())
    return;

  const Color color =
      this->dashB ? PlayerHair::NORMAL_COLOR : PlayerHair::USED_COLOR;
  this->effect.add(this->player.captureSnapshot(), color);
}

} // namespace celeste::game
