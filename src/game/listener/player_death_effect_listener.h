#pragma once

#include "engine/event/event_manager.h"
#include "game/effect/player_death_effect.h"

#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class RenderSpace;
}

namespace celeste::game {

class PlayerDeathEffectListener {
private:
  PlayerDeathEffect effect;
  std::vector<event::EventManager::Subscription> subscriptions;

public:
  PlayerDeathEffectListener(asset::AssetScope &assets,
                            render::RenderSpace &space, int order);

  void subscribe(event::EventManager &events);
  void update(float dt);
};

} // namespace celeste::game
