#include "engine/audio/audio_manager.h"

#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_source.h"
#include "engine/audio/default_audio_backend.h"

#include <cstdio>
#include <memory>
#include <utility>

namespace celeste::audio {

using namespace celeste::service;

namespace {

AudioSource makeSource(const AudioClip &clip) {
  return AudioSource(clip.getData(), clip.getSize(), clip.getSourcePath(),
                     clip.weak_from_this().lock());
}

} // namespace

AudioManager::AudioManager(AudioBackendFactory factory)
    : factory(std::move(factory)) {}

AudioManager::~AudioManager() { this->shutdown(); }

bool AudioManager::initialize(ServiceHost &) {
  if (this->backend != nullptr)
    return true;

  if (this->factory)
    this->backend = this->factory();
  else
    this->backend = std::make_unique<DefaultAudioBackend>();

  if (this->backend == nullptr) {
    std::fprintf(stderr, "音频后端创建失败\n");
    return true;
  }

  if (!this->backend->initialize()) {
    std::fprintf(stderr, "音频后端初始化失败，音频功能已禁用\n");
    this->backend->shutdown();
    this->backend.reset();
    return true;
  }

  this->available = true;
  return true;
}

void AudioManager::shutdown() {
  if (this->backend != nullptr) {
    this->backend->shutdown();
    this->backend.reset();
  }

  this->voices.clear();
  this->pausedGroups = 0;
  this->available = false;
}

std::uint32_t AudioManager::groupMask(AudioGroup group) {
  return 1u << static_cast<std::uint32_t>(group);
}

bool AudioManager::preload(const AudioClip &clip) {
  if (!this->available || this->backend == nullptr)
    return false;

  return this->backend->preload(makeSource(clip));
}

AudioHandle AudioManager::play(const AudioClip &clip,
                               const AudioPlayOptions &options) {
  if (!this->available || this->backend == nullptr)
    return INVALID_AUDIO_HANDLE;

  const AudioHandle handle = this->backend->play(makeSource(clip), options);
  if (handle == INVALID_AUDIO_HANDLE)
    return handle;

  this->voices.push_back({handle, options.group});
  if ((this->pausedGroups & AudioManager::groupMask(options.group)) != 0)
    this->backend->pause(handle);

  return handle;
}

void AudioManager::stop(AudioHandle handle) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->stop(handle);
}

void AudioManager::fadeOut(AudioHandle handle, float fadeOutSeconds) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->fadeOut(handle, fadeOutSeconds);
}

void AudioManager::pause(AudioHandle handle) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->pause(handle);
}

void AudioManager::resume(AudioHandle handle) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->resume(handle);
}

void AudioManager::setVolume(AudioHandle handle, float volume) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->setVolume(handle, volume);
}

void AudioManager::setPitch(AudioHandle handle, float pitch) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->setPitch(handle, pitch);
}

void AudioManager::setLowPass(AudioHandle handle, float cutoffHz) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->setLowPass(handle, cutoffHz);
}

void AudioManager::setLooping(AudioHandle handle, bool loop) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->setLooping(handle, loop);
}

void AudioManager::pauseGroup(AudioGroup group) {
  if (!this->available || this->backend == nullptr)
    return;

  const std::uint32_t mask = AudioManager::groupMask(group);
  if ((this->pausedGroups & mask) != 0)
    return;

  this->pausedGroups |= mask;
  for (const GroupedVoice &voice : this->voices) {
    if (voice.group == group)
      this->backend->pause(voice.handle);
  }
}

void AudioManager::resumeGroup(AudioGroup group) {
  if (!this->available || this->backend == nullptr)
    return;

  const std::uint32_t mask = AudioManager::groupMask(group);
  if ((this->pausedGroups & mask) == 0)
    return;

  this->pausedGroups &= ~mask;
  for (const GroupedVoice &voice : this->voices) {
    if (voice.group == group)
      this->backend->resume(voice.handle);
  }
}

bool AudioManager::isPlaying(AudioHandle handle) const {
  if (!this->available || this->backend == nullptr)
    return false;

  return this->backend->isPlaying(handle);
}

void AudioManager::setMasterVolume(float volume) {
  if (!this->available || this->backend == nullptr)
    return;

  this->backend->setMasterVolume(volume);
}

bool AudioManager::isAvailable() const { return this->available; }

void AudioManager::update() {
  if (this->backend == nullptr)
    return;

  for (auto it = this->voices.begin(); it != this->voices.end();) {
    const bool paused =
        (this->pausedGroups & AudioManager::groupMask(it->group)) != 0;
    if (!paused && !this->backend->isPlaying(it->handle))
      it = this->voices.erase(it);
    else
      ++it;
  }

  this->backend->update();
}

} // namespace celeste::audio
