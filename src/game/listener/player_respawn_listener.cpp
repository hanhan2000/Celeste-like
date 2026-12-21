#include "game/listener/player_respawn_listener.h"

#include "game/entity/player.h"
#include "game/event/player_dead.h"
#include "game/map/level.h"

namespace celeste::game {

using namespace celeste::event;

void PlayerRespawnListener::subscribe(EventManager &events) {
  this->subscriptions.clear();
  this->subscriptions.push_back(events.subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &event) {
        if (this->pending.has_value())
          return;

        this->pending = Pending{&event.getPlayer(), &event.getLevel(), 0.0f};
      }));
}

void PlayerRespawnListener::update(float dt) {
  if (!this->pending.has_value())
    return;

  this->pending->elapsed += dt;
  if (this->pending->elapsed < PlayerRespawnListener::DELAY)
    return;

  const Pending pending = *this->pending;
  this->pending.reset();
  pending.player->respawn(pending.level->getRespawnPoint());
}

} // namespace celeste::game
