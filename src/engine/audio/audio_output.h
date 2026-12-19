#pragma once

#include <cstdint>

struct AudioOutputConfig {
  std::uint32_t sampleRate = 48000;
  std::uint32_t channels = 2;
};

using AudioRenderCallback =
    void (*)(void *user, float *output, std::uint32_t frameCount);

class AudioOutput {
public:
  virtual ~AudioOutput() = default;

  virtual bool initialize(const AudioOutputConfig &config,
                          AudioRenderCallback callback, void *user) = 0;

  virtual void shutdown() = 0;
};
