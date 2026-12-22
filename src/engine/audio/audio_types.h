#pragma once

#include <cstdint>

namespace celeste::audio {

using AudioHandle = std::uint64_t;

inline constexpr AudioHandle INVALID_AUDIO_HANDLE = 0;

enum class AudioGroup : std::uint8_t {
  Music,
  Ambience,
  Gameplay,
  Ui,
};

struct AudioPlayOptions {
  float volume = 1.0f;
  float pitch = 1.0f;
  bool loop = false;
  float fadeInSeconds = 0.0f;
  AudioGroup group = AudioGroup::Gameplay;
};

} // namespace celeste::audio
