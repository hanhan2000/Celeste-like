#include "game/audio/audio_director.h"

#include "engine/asset/asset.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/service/service_host.h"

#include <algorithm>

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
    for (MusicLayer &layer : this->layers) {
      if (layer.handle != INVALID_AUDIO_HANDLE)
        this->audio->stop(layer.handle);
    }
  }

  this->music = INVALID_AUDIO_HANDLE;
  this->ambience = INVALID_AUDIO_HANDLE;
  this->musicPath.clear();
  this->ambiencePath.clear();
  this->pauseEffects = false;
  this->layers.clear();
}

void AudioDirector::setMusic(const char *path, float volume,
                             float fadeInSeconds, float fadeOutSeconds,
                             bool loop) {
  this->stopLayeredMusic(fadeOutSeconds);
  this->switchTrack(this->musicPath, this->music, path, volume, fadeInSeconds,
                    fadeOutSeconds, AudioGroup::Music, loop);
}

void AudioDirector::setAmbience(const char *path, float volume,
                                float fadeInSeconds, float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, path, volume,
                    fadeInSeconds, fadeOutSeconds, AudioGroup::Ambience, true);
}

void AudioDirector::stopMusic(float fadeOutSeconds) {
  this->stopLayeredMusic(fadeOutSeconds);
  this->switchTrack(this->musicPath, this->music, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds, AudioGroup::Music, true);
}

void AudioDirector::stopAmbience(float fadeOutSeconds) {
  this->switchTrack(this->ambiencePath, this->ambience, nullptr, 0.0f, 0.0f,
                    fadeOutSeconds, AudioGroup::Ambience, true);
}

void AudioDirector::setLayeredMusic(const std::vector<std::string> &paths,
                                    const std::vector<bool> &enabled,
                                    float volume, float fadeInSeconds) {
  if (this->audio == nullptr || this->assets == nullptr)
    return;

  bool samePaths = this->layers.size() == paths.size();
  if (samePaths) {
    for (std::size_t i = 0; i < paths.size(); ++i)
      if (this->layers[i].path != paths[i]) {
        samePaths = false;
        break;
      }
  }

  if (samePaths) {
    this->layerVolume = volume;
    this->setMusicLayers(enabled);
    return;
  }

  this->stopLayeredMusic(0.4f);
  if (this->music != INVALID_AUDIO_HANDLE) {
    this->audio->fadeOut(this->music, 0.4f);
    this->music = INVALID_AUDIO_HANDLE;
    this->musicPath.clear();
  }

  this->layerVolume = volume;
  for (std::size_t i = 0; i < paths.size(); ++i) {
    MusicLayer layer;
    layer.path = paths[i];
    const bool on = i < enabled.size() && enabled[i];
    if (!layer.path.empty()) {
      AudioClip *clip = this->assets->get<AudioClip>(layer.path.c_str());
      if (clip != nullptr) {
        layer.volume = on ? volume : 0.0f;
        layer.targetVolume = layer.volume;
        layer.handle = this->audio->play(
            *clip, AudioPlayOptions{
                       .volume = layer.volume,
                       .pitch = 1.0f,
                       .loop = true,
                       .fadeInSeconds = fadeInSeconds,
                       .group = AudioGroup::Music,
                   });
        if (layer.handle != INVALID_AUDIO_HANDLE && this->pauseEffects)
          this->audio->setLowPass(layer.handle, MUSIC_PAUSE_LOWPASS_HZ);
      }
    }
    this->layers.push_back(std::move(layer));
  }
}

void AudioDirector::setMusicLayers(const std::vector<bool> &enabled) {
  for (std::size_t i = 0; i < this->layers.size(); ++i) {
    const bool on = i < enabled.size() && enabled[i];
    this->layers[i].targetVolume = on ? this->layerVolume : 0.0f;
  }
}

void AudioDirector::stopLayeredMusic(float fadeOutSeconds) {
  if (this->audio != nullptr) {
    for (MusicLayer &layer : this->layers)
      if (layer.handle != INVALID_AUDIO_HANDLE)
        this->audio->fadeOut(layer.handle, fadeOutSeconds);
  }
  this->layers.clear();
}

void AudioDirector::update(float dt) {
  if (this->audio == nullptr || dt <= 0.0f)
    return;

  const float step = 2.0f * dt;
  for (MusicLayer &layer : this->layers) {
    if (layer.handle == INVALID_AUDIO_HANDLE)
      continue;
    if (layer.volume == layer.targetVolume)
      continue;

    layer.volume += std::clamp(layer.targetVolume - layer.volume, -step, step);
    this->audio->setVolume(layer.handle, layer.volume);
  }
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
  for (MusicLayer &layer : this->layers)
    if (layer.handle != INVALID_AUDIO_HANDLE)
      this->audio->setLowPass(layer.handle,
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
