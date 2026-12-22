#include "game/audio/sfx.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/scene/scene.h"

namespace celeste::game {

using namespace celeste::audio;

void playSfx(scene::Scene &scene, const char *path, float volume) {
  if (path == nullptr)
    return;

  AudioManager *audio = scene.getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *clip = scene.getAssets().load<AudioClip>(path);
  if (clip == nullptr)
    return;

  audio->play(*clip, AudioPlayOptions{
                         .volume = volume,
                         .group = AudioGroup::Gameplay,
                     });
}

} // namespace celeste::game
