#pragma once

#include "engine/event/event_manager.h"

#include <random>
#include <vector>

namespace celeste::particle {
class ParticleManager;
}

namespace celeste::game {

class EntityLandEvent;
class BridgeSupportBreakEvent;
class CrumbleBlockDustEvent;
class ParticlePresets;
class PlayerDashParticleEvent;
class PlayerWallSlideEvent;
class RefillParticleEvent;
class SnowWallFallEvent;
class SnowWallLandEvent;
class StrawberryWingsBurstEvent;

class ParticleListener {
private:
  particle::ParticleManager &particles;
  ParticlePresets &presets;

  std::mt19937 &random;

  std::vector<event::EventManager::Subscription> subscriptions;

  void onEntityLand(const EntityLandEvent &event);

  void onPlayerDashParticle(const PlayerDashParticleEvent &event);

  void onPlayerWallSlide(const PlayerWallSlideEvent &event);

  void onSnowWallFall(const SnowWallFallEvent &event);

  void onSnowWallLand(const SnowWallLandEvent &event);

  void onBridgeSupportBreak(const BridgeSupportBreakEvent &event);

  void onCrumbleBlockDust(const CrumbleBlockDustEvent &event);

  void onStrawberryWingsBurst(const StrawberryWingsBurstEvent &event);

  void onRefillParticle(const RefillParticleEvent &event);

public:
  ParticleListener(particle::ParticleManager &particles, ParticlePresets &presets,
                   std::mt19937 &random);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
