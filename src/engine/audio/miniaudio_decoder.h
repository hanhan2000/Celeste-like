#pragma once

#include "engine/audio/audio_decoder.h"

class MiniaudioDecoder : public AudioDecoder {
public:
  bool decode(const AudioClip &clip, AudioBuffer &buffer) override;
};
