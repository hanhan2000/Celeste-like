#include "game/audio/audio_director.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/service/service_host.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;

bool AudioDirector::initialize(service::ServiceHost &host) {
  this->assets = host.require<AssetManager>();
  this->audio = host.require<AudioManager>();
  return this->assets != nullptr && this->audio != nullptr;
}

void AudioDirector::shutdown() {
  if (this->audio != nullptr) {
    if (this->music != INVALID_AUDIO_HANDLE)
      this->audio->stop(this->music);
    if (this->ambience != INVALID_AUDIO_HANDLE)
      this->audio->stop(this->ambience);
  }

  this->music = INVALID_AUDIO_HANDLE;
  this->ambience = INVALID_AUDIO_HANDLE;
  this->musicPath.clear();
  this->ambiencePath.clear();
}

void AudioDirector::setMusic(const char *path, float volume,
                             float fadeInSeconds, float fadeOutSeconds) {
  this->switchTrack(this->musicPath, this->music, path, volume, fadeInSeconds,
                    fadeOutSeconds);
}

void AudioDirector::setAmbience(const char *path, float volume,
                                float fadeInSeconds, float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, path, volume,
                    fadeInSeconds, fadeOutSeconds);
}

void AudioDirector::stopMusic(float fadeOutSeconds) {
  this->switchTrack(this->musicPath, this->music, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds);
}

void AudioDirector::stopAmbience(float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds);
}

void AudioDirector::switchTrack(std::string &currentPath, AudioHandle &handle,
                                const char *path, float volume,
                                float fadeInSeconds, float fadeOutSeconds) {
  const bool stop = path == nullptr || *path == '\0';
  if (!stop && handle != INVALID_AUDIO_HANDLE && currentPath == path)
    return;

  if (handle != INVALID_AUDIO_HANDLE && this->audio != nullptr) {
    this->audio->fadeOut(handle, fadeOutSeconds);
    handle = INVALID_AUDIO_HANDLE;
  }

  currentPath.clear();
  if (stop || this->audio == nullptr || this->assets == nullptr)
    return;

  AudioClip *clip = this->assets->get<AudioClip>(path);
  if (clip == nullptr)
    return;

  handle = this->audio->play(*clip, AudioPlayOptions{
                                           .volume = volume,
                                           .pitch = 1.0f,
                                           .loop = true,
                                           .fadeInSeconds = fadeInSeconds,
                                       });
  if (handle != INVALID_AUDIO_HANDLE)
    currentPath = path;
}

} // namespace celeste::game
