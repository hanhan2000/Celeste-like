#pragma once

#include "engine/audio/audio_types.h"

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

audio::AudioHandle playSfx(scene::Scene &scene, const char *path,
                           float volume = 1.0f);

} // namespace celeste::game
