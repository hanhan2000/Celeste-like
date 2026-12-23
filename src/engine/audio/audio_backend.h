#pragma once

#include "engine/audio/audio_types.h"

#include <functional>
#include <memory>

namespace celeste::audio {

class AudioSource;

class AudioBackend {
public:
  virtual ~AudioBackend() = default;

  virtual bool initialize() = 0;
  virtual void shutdown() = 0;

  virtual bool preload(const AudioSource &source) = 0;

  virtual AudioHandle play(const AudioSource &source,
                           const AudioPlayOptions &options) = 0;

  virtual void stop(AudioHandle handle) = 0;
  virtual void fadeOut(AudioHandle handle, float fadeOutSeconds) = 0;
  virtual void pause(AudioHandle handle) = 0;
  virtual void resume(AudioHandle handle) = 0;
  virtual void pauseGroup(AudioGroup group) = 0;
  virtual void resumeGroup(AudioGroup group) = 0;

  virtual void setVolume(AudioHandle handle, float volume) = 0;
  virtual void setPitch(AudioHandle handle, float pitch) = 0;
  virtual void setLowPass(AudioHandle handle, float cutoffHz) = 0;
  virtual void setLooping(AudioHandle handle, bool loop) = 0;

  virtual bool isPlaying(AudioHandle handle) const = 0;

  virtual void setMasterVolume(float volume) = 0;

  virtual void update() = 0;
};

using AudioBackendFactory = std::function<std::unique_ptr<AudioBackend>()>;

} // namespace celeste::audio
