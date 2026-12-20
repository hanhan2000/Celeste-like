#pragma once

#include "engine/event/event_manager.h"

#include <random>
#include <vector>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::audio {
class AudioClip;
class AudioManager;
}

namespace celeste::game {

class Map;
class PlayerDashEvent;
class PlayerDuckEvent;
class PlayerFootstepEvent;
class PlayerJumpEvent;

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
  audio::AudioClip *dashRedLeft = nullptr;
  audio::AudioClip *dashRedRight = nullptr;
  audio::AudioClip *dashPinkLeft = nullptr;
  audio::AudioClip *dashPinkRight = nullptr;
  std::vector<audio::AudioClip *> footstepDirt;
  std::vector<audio::AudioClip *> footstepSnow;
  std::vector<audio::AudioClip *> duckSounds;
  std::vector<audio::AudioClip *> standSounds;

  std::vector<event::EventManager::Subscription> subscriptions;

  audio::AudioClip *load(asset::AssetManager &assets, const char *path);

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDuck(const PlayerDuckEvent &event);
  void onPlayerFootstep(const PlayerFootstepEvent &event);
  void onPlayerJump(const PlayerJumpEvent &event);

public:
  SoundListener(audio::AudioManager &audio, asset::AssetManager &assets, const Map &map,
                std::mt19937 &random);

  void subscribe(event::EventManager &events);
};

} // namespace celeste::game
