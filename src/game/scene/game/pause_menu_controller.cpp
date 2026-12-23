#include "game/scene/game/pause_menu_controller.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_manager.h"
#include "game/audio/audio_director.h"
#include "game/scene/game/pause_menu_layer.h"

#include <memory>
#include <utility>

namespace celeste::game {

using namespace celeste::audio;
using namespace celeste::scene;

PauseMenuController::PauseMenuController(Scene &scene,
                                         input::InputRouter &input,
                                         SceneManager &scenes,
                                         std::function<void()> onPause,
                                         ActionHandler onAction)
    : scene(scene), input(input), scenes(scenes), onPause(std::move(onPause)),
      onAction(std::move(onAction)) {}

PauseMenuController::~PauseMenuController() = default;

void PauseMenuController::open() {
  if (this->paused)
    return;

  const bool pushed = this->scene.getLayers().push([this] {
    return std::make_unique<PauseMenuLayer>(
        [this](PauseAction action) { this->close(action); },
        [this](const char *path) { this->playUiSound(path); });
  });
  if (!pushed)
    return;

  this->barrier.emplace(this->input.barrier());
  this->paused = true;
  if (this->onPause)
    this->onPause();
  this->scenes.setPaused(true);

  AudioDirector *audio = this->scene.getService<AudioDirector>();
  if (audio != nullptr)
    audio->setPauseEffects(true);
}

void PauseMenuController::close(PauseAction action) {
  this->paused = false;
  this->barrier.reset();

  AudioDirector *audio = this->scene.getService<AudioDirector>();
  if (audio != nullptr)
    audio->setPauseEffects(false);

  this->scenes.setPaused(false);

  if (this->onAction)
    this->onAction(action);
}

void PauseMenuController::playUiSound(const char *path) {
  if (path == nullptr)
    return;

  AudioManager *audio = this->scene.getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *clip = this->scene.getAssets().load<AudioClip>(path);
  if (clip != nullptr)
    audio->play(*clip, AudioPlayOptions{
                           .volume = 1.0f,
                           .group = AudioGroup::Ui,
                       });
}

} // namespace celeste::game
