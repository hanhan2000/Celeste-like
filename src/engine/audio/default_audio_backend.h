#pragma once

#include "engine/audio/audio_backend.h"
#include "engine/audio/audio_decoder.h"
#include "engine/audio/audio_output.h"

#include <cstdint>
#include <memory>

namespace celeste::audio {

class DefaultAudioBackend : public AudioBackend {
private:
  struct Impl;

  std::unique_ptr<Impl> impl;

  static void onRender(void *user, float *output, std::uint32_t frameCount);

  void render(float *output, std::uint32_t frameCount);

public:
  DefaultAudioBackend(std::unique_ptr<AudioOutput> output = nullptr,
                      std::unique_ptr<AudioDecoder> decoder = nullptr);
  ~DefaultAudioBackend() override;

  DefaultAudioBackend(const DefaultAudioBackend &) = delete;
  DefaultAudioBackend &operator=(const DefaultAudioBackend &) = delete;

  bool initialize() override;
  void shutdown() override;

  bool preload(const AudioSource &source) override;

  AudioHandle play(const AudioSource &source,
                   const AudioPlayOptions &options) override;

  void stop(AudioHandle handle) override;
  void fadeOut(AudioHandle handle, float fadeOutSeconds) override;
  void pause(AudioHandle handle) override;
  void resume(AudioHandle handle) override;
  void pauseGroup(AudioGroup group) override;
  void resumeGroup(AudioGroup group) override;

  void setVolume(AudioHandle handle, float volume) override;
  void setPitch(AudioHandle handle, float pitch) override;
  void setLowPass(AudioHandle handle, float cutoffHz) override;
  void setLooping(AudioHandle handle, bool loop) override;

  bool isPlaying(AudioHandle handle) const override;

  void setMasterVolume(float volume) override;

  void update() override;
};

} // namespace celeste::audio
