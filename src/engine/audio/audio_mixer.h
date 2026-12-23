#pragma once

#include "engine/audio/audio_buffer.h"
#include "engine/audio/audio_output.h"
#include "engine/audio/audio_types.h"

#include <cstdint>
#include <memory>

namespace celeste::audio {

class AudioMixer {
private:
  struct Impl;

  std::unique_ptr<Impl> impl;

public:
  explicit AudioMixer(const AudioOutputConfig &config);
  ~AudioMixer();

  AudioMixer(const AudioMixer &) = delete;
  AudioMixer &operator=(const AudioMixer &) = delete;

  AudioHandle play(std::shared_ptr<const AudioBuffer> buffer,
                   const AudioPlayOptions &options);

  void stop(AudioHandle handle);
  void fadeOut(AudioHandle handle, float fadeOutSeconds);
  void pause(AudioHandle handle);
  void resume(AudioHandle handle);
  void pauseGroup(AudioGroup group);
  void resumeGroup(AudioGroup group);

  void setVolume(AudioHandle handle, float volume);
  void setPitch(AudioHandle handle, float pitch);
  void setLowPass(AudioHandle handle, float cutoffHz);
  void setLooping(AudioHandle handle, bool loop);

  bool isPlaying(AudioHandle handle) const;

  void setMasterVolume(float volume);

  void render(float *output, std::uint32_t frameCount);

  void clear();
};

} // namespace celeste::audio
