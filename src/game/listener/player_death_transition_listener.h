#pragma once

#include "engine/event/event_manager.h"
#include "engine/input/input_router.h"
#include "engine/script/task_runner.h"

#include <optional>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::game {

class Player;
class Level;

class PlayerDeathTransitionListener {
private:
  asset::AssetScope &assets;
  effect::ScreenEffects &screenEffects;
  input::InputRouter &inputRouter;
  Level &level;
  script::TaskRunner &taskRunner;

  script::TaskScope tasks;
  script::TaskHandle task;
  std::optional<input::InputRouter::Barrier> inputBarrier;
  std::vector<event::EventManager::Subscription> subscriptions;

  script::Task run(Player &player);

public:
  PlayerDeathTransitionListener(asset::AssetScope &assets,
                                effect::ScreenEffects &screenEffects,
                                input::InputRouter &inputRouter, Level &level,
                                script::TaskRunner &taskRunner);
  ~PlayerDeathTransitionListener();

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
