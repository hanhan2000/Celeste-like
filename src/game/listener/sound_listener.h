#pragma once

class AssetManager;
class AudioClip;
class AudioManager;
class EventManager;
class PlayerDashEvent;
class PlayerJumpEvent;

class SoundListener {
private:
  AudioManager &audio;

  AudioClip *jump = nullptr;
  AudioClip *jumpWallLeft = nullptr;
  AudioClip *jumpWallRight = nullptr;
  AudioClip *jumpClimbLeft = nullptr;
  AudioClip *jumpClimbRight = nullptr;
  AudioClip *dashRedLeft = nullptr;
  AudioClip *dashRedRight = nullptr;
  AudioClip *dashPinkLeft = nullptr;
  AudioClip *dashPinkRight = nullptr;

  AudioClip *load(AssetManager &assets, const char *path);

  void onPlayerDash(const PlayerDashEvent &event);
  void onPlayerJump(const PlayerJumpEvent &event);

public:
  SoundListener(AudioManager &audio, AssetManager &assets);

  void subscribe(EventManager &events);
};
