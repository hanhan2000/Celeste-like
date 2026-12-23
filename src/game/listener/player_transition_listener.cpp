#include "game/listener/player_transition_listener.h"

#include "game/entity/player/player.h"
#include "game/event/room_transition.h"

namespace celeste::game {

using namespace celeste::event;

PlayerTransitionListener::PlayerTransitionListener(Player &player)
    : player(player) {}

void PlayerTransitionListener::subscribe(EventManager &events) {
  this->subscriptions.push_back(events.subscribe<RoomTransitionEvent>(
      [this](const RoomTransitionEvent &event) {
        if (event.getDirection() != MapLayout::Side::Up)
          return;

        this->player.beforeUpTransition();
      }));
}

} // namespace celeste::game
