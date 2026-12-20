#pragma once

#include <cstdint>
#include <vector>

namespace celeste::audio {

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

} // namespace celeste::audio
