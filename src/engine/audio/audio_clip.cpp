#include "engine/audio/audio_clip.h"

#include <utility>

namespace celeste::audio {

bool AudioClip::create(std::string sourcePath,
                       std::vector<std::uint8_t> data) {
  if (sourcePath.empty() || data.empty())
    return false;

  this->sourcePath = std::move(sourcePath);
  this->data = std::move(data);
  return true;
}

} // namespace celeste::audio
