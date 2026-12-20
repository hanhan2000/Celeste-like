#pragma once

#include "engine/render/mesh_instance.h"
#include "game/render/mountain_camera.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class RenderSpace;
}

namespace celeste::game {

enum class TitleBackdropMode {
  Logo,
  Menu,
};

class TitleBackdrop {
private:
  MountainCamera mountainCamera;

  render::MeshInstance mountainInstance;
  render::MeshInstance mountainWallInstance;
  render::MeshInstance skyboxInstance;
  render::MeshInstance buildingsInstance;
  render::MeshInstance fogFarInstance;
  render::MeshInstance fogNearInstance;

  float fogAngle = 0.0f;

public:
  void open(asset::AssetScope &assets, render::RenderSpace &space);
  void setMode(TitleBackdropMode mode);
  render::RenderView present(float frameDelta);
};

} // namespace celeste::game
