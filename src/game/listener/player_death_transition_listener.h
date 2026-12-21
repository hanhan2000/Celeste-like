#pragma once

#include "engine/event/event_manager.h"
#include "engine/input/input_router.h"
#include "engine/script/task.h"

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

  float screenWidth = 0.0f;
  float screenHeight = 0.0f;

  script::Task task;
  std::optional<input::InputRouter::Barrier> inputBarrier;
  std::vector<event::EventManager::Subscription> subscriptions;

  script::Task run(Player &player, Level &level);

public:
  PlayerDeathTransitionListener(asset::AssetScope &assets,
                                effect::ScreenEffects &screenEffects,
                                input::InputRouter &inputRouter,
                                float screenWidth, float screenHeight);

  void subscribe(event::EventManager &events);

  void update(float dt);
};

} // namespace celeste::game
