#pragma once

#include <random>
#include <vector>

class AssetManager;
class AudioClip;
class AudioManager;
class EventManager;
class Map;
class PlayerDashEvent;
class PlayerDuckEvent;
class PlayerFootstepEvent;
class PlayerJumpEvent;

class SoundListener {
private:
  AudioManager &audio;
  const Map &map;
  std::mt19937 &random;

  AudioClip *jump = nullptr;
  AudioClip *jumpWallLeft = nullptr;
  AudioClip *jumpWallRight = nullptr;
  AudioClip *jumpClimbLeft = nullptr;
  AudioClip *jumpClimbRight = nullptr;
  AudioClip *dashRedLeft = nullptr;
  AudioClip *dashRedRight = nullptr;
  AudioClip *dashPinkLeft = nullptr;
  AudioClip *dashPinkRight = nullptr;
  std::vector<AudioClip *> footstepDirt;
  std::vector<AudioClip *> footstepSnow;
  std::vector<AudioClip *> duckSounds;
  std::vector<AudioClip *> standSounds;

  AudioClip *load(AssetManager &assets, const char *path);

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerDuck(const PlayerDuckEvent &event);
  void onPlayerFootstep(const PlayerFootstepEvent &event);
  void onPlayerJump(const PlayerJumpEvent &event);

public:
  SoundListener(AudioManager &audio, AssetManager &assets, const Map &map,
                std::mt19937 &random);

  void subscribe(EventManager &events);
};
