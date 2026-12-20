#pragma once

#include "engine/audio/audio_decoder.h"

namespace celeste::audio {

class MiniaudioDecoder : public AudioDecoder {
public:
  bool decode(const AudioSource &source, AudioBuffer &buffer) override;
};

} // namespace celeste::audio
