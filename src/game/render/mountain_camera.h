#pragma once

#include "engine/core/camera3d.h"
#include "engine/render/render_view.h"

namespace celeste::game {

class MountainCamera {
private:
  core::Camera3D camera;
  float orbitAngle = 0.0f;
  bool orbiting = false;

public:
  MountainCamera();

  void snapToTitle();
  void snapToMenu();
  void update(float dt);

  render::RenderView getView(float aspect) const;
};

} // namespace celeste::game
