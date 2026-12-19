#pragma once

#include "engine/core/camera3d.h"
#include "engine/render/render_view.h"

class MountainCamera {
private:
  Camera3D camera;
  float orbitAngle = 0.0f;
  bool orbiting = false;

public:
  MountainCamera();

  void snapToTitle();
  void snapToMenu();
  void update(float dt);

  RenderView getView(float aspect) const;
};
