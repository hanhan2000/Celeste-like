#include "game/audio/sfx.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/scene/scene.h"

namespace celeste::game {

using namespace celeste::audio;

audio::AudioHandle playSfx(scene::Scene &scene, const char *path,
                           float volume) {
  if (path == nullptr)
    return INVALID_AUDIO_HANDLE;

  AudioManager *audio = scene.getService<AudioManager>();
  if (audio == nullptr)
    return INVALID_AUDIO_HANDLE;

  AudioClip *clip = scene.getAssets().load<AudioClip>(path);
  if (clip == nullptr)
    return INVALID_AUDIO_HANDLE;

  return audio->play(*clip, AudioPlayOptions{
                                 .volume = volume,
                                 .group = AudioGroup::Gameplay,
                             });
}

} // namespace celeste::game
