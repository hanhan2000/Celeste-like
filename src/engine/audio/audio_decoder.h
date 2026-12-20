#pragma once

#include "engine/audio/audio_buffer.h"

namespace celeste::audio {

class AudioSource;

class AudioDecoder {
public:
  virtual ~AudioDecoder() = default;

  virtual bool decode(const AudioSource &source, AudioBuffer &buffer) = 0;
};

} // namespace celeste::audio
