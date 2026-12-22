#include "game/audio/audio_director.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/service/service_host.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;

namespace {

// 原版通过 FMOD snapshot:/pause_menu 对 music 总线做低通，
// 这里用单极低通近似，截止频率按听感选取。
constexpr float MUSIC_PAUSE_LOWPASS_HZ = 800.0f;

} // namespace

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
  this->pauseEffects = false;
}

void AudioDirector::setMusic(const char *path, float volume,
                             float fadeInSeconds, float fadeOutSeconds,
                             bool loop) {
  this->switchTrack(this->musicPath, this->music, path, volume, fadeInSeconds,
                    fadeOutSeconds, AudioGroup::Music, loop);
}

void AudioDirector::setAmbience(const char *path, float volume,
                                float fadeInSeconds, float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, path, volume,
                    fadeInSeconds, fadeOutSeconds, AudioGroup::Ambience, true);
}

void AudioDirector::stopMusic(float fadeOutSeconds) {
  this->switchTrack(this->musicPath, this->music, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds, AudioGroup::Music, true);
}

void AudioDirector::stopAmbience(float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds, AudioGroup::Ambience, true);
}

void AudioDirector::setPauseEffects(bool enabled) {
  if (this->pauseEffects == enabled)
    return;

  this->pauseEffects = enabled;
  if (this->audio == nullptr)
    return;

  if (enabled)
    this->audio->pauseGroup(AudioGroup::Gameplay);
  else
    this->audio->resumeGroup(AudioGroup::Gameplay);

  if (this->music != INVALID_AUDIO_HANDLE)
    this->audio->setLowPass(this->music,
                            enabled ? MUSIC_PAUSE_LOWPASS_HZ : 0.0f);
}

void AudioDirector::switchTrack(std::string &currentPath, AudioHandle &handle,
                                const char *path, float volume,
                                float fadeInSeconds, float fadeOutSeconds,
                                AudioGroup group, bool loop) {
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
                                           .loop = loop,
                                           .fadeInSeconds = fadeInSeconds,
                                           .group = group,
                                       });
  if (handle == INVALID_AUDIO_HANDLE)
    return;

  currentPath = path;
  if (group == AudioGroup::Music && this->pauseEffects)
    this->audio->setLowPass(handle, MUSIC_PAUSE_LOWPASS_HZ);
}

} // namespace celeste::game
