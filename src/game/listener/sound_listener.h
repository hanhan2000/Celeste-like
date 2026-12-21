#pragma once

#include "engine/audio/audio_types.h"
#include "engine/event/event_manager.h"

#include <random>
#include <unordered_map>
#include <vector>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::audio {
class AudioClip;
class AudioManager;
} // namespace celeste::audio

namespace celeste::game {

class Map;
class Bridge;
class BridgeCollapseEvent;
class BridgeCollapseEndEvent;
class BridgeSupportBreakEvent;
class GrannyLaughEvent;
class PlayerDeadEvent;
class PlayerDashEvent;
class PlayerDuckEvent;
class PlayerFootstepEvent;
class PlayerJumpEvent;
class SnowWall;
class SnowWallFallEvent;
class SnowWallLandEvent;
class SnowWallShakeEvent;

class SoundListener {
private:
  audio::AudioManager &audio;
  const Map &map;
  std::mt19937 &random;

  audio::AudioClip *jump = nullptr;
  audio::AudioClip *jumpWallLeft = nullptr;
  audio::AudioClip *jumpWallRight = nullptr;
  audio::AudioClip *jumpClimbLeft = nullptr;
  audio::AudioClip *jumpClimbRight = nullptr;

  audio::AudioClip *death = nullptr;

  audio::AudioClip *dashRedLeft = nullptr;
  audio::AudioClip *dashRedRight = nullptr;
  audio::AudioClip *dashPinkLeft = nullptr;
  audio::AudioClip *dashPinkRight = nullptr;

  std::vector<audio::AudioClip *> footstepDirt;
  std::vector<audio::AudioClip *> footstepSnow;

  std::vector<audio::AudioClip *> duckSounds;

  std::vector<audio::AudioClip *> standSounds;

  audio::AudioClip *grannyLaughFirstPhrase = nullptr;
  std::vector<audio::AudioClip *> grannyLaughOneHa;

  audio::AudioClip *snowWallShake = nullptr;
  audio::AudioClip *snowWallRelease = nullptr;
  audio::AudioClip *snowWallLand = nullptr;

  std::unordered_map<const SnowWall *, audio::AudioHandle> snowWallShakes;

  audio::AudioClip *bridgeRumble = nullptr;
  std::vector<audio::AudioClip *> bridgeSupportBreaks;

  std::unordered_map<const Bridge *, audio::AudioHandle> bridgeRumbles;

  std::vector<event::EventManager::Subscription> subscriptions;

  audio::AudioClip *load(asset::AssetManager &assets, const char *path);

  void onPlayerDead(const PlayerDeadEvent &event);

  void onPlayerDash(const PlayerDashEvent &event);

  void onPlayerDuck(const PlayerDuckEvent &event);

  void onPlayerFootstep(const PlayerFootstepEvent &event);

  void onPlayerJump(const PlayerJumpEvent &event);

  void onSnowWallShake(const SnowWallShakeEvent &event);

  void onSnowWallFall(const SnowWallFallEvent &event);

  void onSnowWallLand(const SnowWallLandEvent &event);

  void onGrannyLaugh(const GrannyLaughEvent &event);

  void onBridgeCollapse(const BridgeCollapseEvent &event);

  void onBridgeCollapseEnd(const BridgeCollapseEndEvent &event);

  void onBridgeSupportBreak(const BridgeSupportBreakEvent &event);

  void stopSnowWallShake(const SnowWall *source);

  void stopBridgeRumbles();

public:
  SoundListener(audio::AudioManager &audio, asset::AssetManager &assets,
                const Map &map, std::mt19937 &random);
  ~SoundListener();

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
