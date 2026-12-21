#include "game/scene/level_transition.h"

#include "engine/core/camera.h"
#include "game/entity/player.h"
#include "game/map/level.h"
#include "game/map/map.h"

namespace celeste::game {

using namespace celeste::core;

LevelTransition::LevelTransition(Map &map, Camera2D &camera)
    : map(map), camera(camera) {}

void LevelTransition::update() {
  if (!this->map.isSwitchingLevel()) {
    this->cameraStarted = false;
    return;
  }

  if (this->cameraStarted)
    return;

  this->cameraStarted = true;

  const Level &level = this->map.getCurrentLevel();
  const LevelAsset &asset = level.getAsset();

  this->camera.setBounds(
      static_cast<float>(asset.getX()), static_cast<float>(asset.getY()),
      static_cast<float>(asset.getWidth()), level.getCameraBoundsHeight());
  this->camera.transition(this->map.getPlayer().getRenderFoot(),
                          level.getCameraOffset(),
                          LevelTransition::CAMERA_TRANSITION_DURATION);
}

} // namespace celeste::game
