#pragma once

#include <random>

class EntityLandEvent;
class EventManager;
class ParticleManager;
class ParticlePresets;
class PlayerDashParticleEvent;
class PlayerWallSlideEvent;
class SnowWallFallEvent;
class SnowWallLandEvent;

class ParticleListener {
private:
  ParticleManager &particles;
  ParticlePresets &presets;

  std::mt19937 &random;

  void onEntityLand(const EntityLandEvent &event);

  void onPlayerDashParticle(const PlayerDashParticleEvent &event);

  void onPlayerWallSlide(const PlayerWallSlideEvent &event);

  void onSnowWallFall(const SnowWallFallEvent &event);

  void onSnowWallLand(const SnowWallLandEvent &event);

public:
  ParticleListener(ParticleManager &particles, ParticlePresets &presets,
                   std::mt19937 &random);

  void subscribe(EventManager &events);
};
