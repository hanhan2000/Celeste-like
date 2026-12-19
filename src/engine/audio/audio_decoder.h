#pragma once

#include <cstdint>
#include <vector>

class AudioClip;

struct AudioBuffer {
  std::vector<float> samples;
  std::uint32_t channels = 0;
  std::uint32_t sampleRate = 0;

  std::uint64_t getFrameCount() const {
    if (this->channels == 0)
      return 0;

    return static_cast<std::uint64_t>(this->samples.size()) / this->channels;
  }
};

class AudioDecoder {
public:
  virtual ~AudioDecoder() = default;

  virtual bool decode(const AudioClip &clip, AudioBuffer &buffer) = 0;
};
