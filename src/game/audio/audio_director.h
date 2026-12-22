#pragma once

#include "engine/audio/audio_types.h"
#include "engine/service/service.h"

#include <string>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::audio {
class AudioManager;
}

namespace celeste::game {

// 跨场景的当前 BGM/环境声，对应原版 Audio.SetMusic / SetAmbience：
// 同名资源不重启；换曲时旧的淡出、新的开始；空路径表示停止。
class AudioDirector : public service::Service {
private:
  asset::AssetManager *assets = nullptr;
  audio::AudioManager *audio = nullptr;

  std::string musicPath;
  audio::AudioHandle music = audio::INVALID_AUDIO_HANDLE;
  std::string ambiencePath;
  audio::AudioHandle ambience = audio::INVALID_AUDIO_HANDLE;
  bool pauseEffects = false;

  void switchTrack(std::string &currentPath, audio::AudioHandle &handle,
                   const char *path, float volume, float fadeInSeconds,
                   float fadeOutSeconds, audio::AudioGroup group, bool loop);

public:
  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  void setMusic(const char *path, float volume, float fadeInSeconds = 0.0f,
                float fadeOutSeconds = 0.4f, bool loop = true);
  void setAmbience(const char *path, float volume, float fadeInSeconds = 0.0f,
                   float fadeOutSeconds = 0.4f);
  void stopMusic(float fadeOutSeconds);
  void stopAmbience(float fadeOutSeconds);

  // 原版暂停时的音频处理：低通 BGM、暂停 gameplay_sfx。
  void setPauseEffects(bool enabled);
};

} // namespace celeste::game
