#pragma once

#include "engine/event/event_manager.h"

#include <optional>
#include <vector>

namespace celeste::game {

class Player;
class Level;

class PlayerRespawnListener {
private:
  struct Pending {
    Player *player = nullptr;
    Level *level = nullptr;
    float elapsed = 0.0f;
  };

  static constexpr float DELAY = 0.8f;

  std::optional<Pending> pending;
  std::vector<event::EventManager::Subscription> subscriptions;

public:
  void subscribe(event::EventManager &events);
  void update(float dt);
};

} // namespace celeste::game
