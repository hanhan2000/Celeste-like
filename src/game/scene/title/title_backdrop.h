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
  bool loaded = false;
  bool opened = false;

public:
  void load(asset::AssetScope &assets);
  void open(render::RenderSpace &space);
  void close();
  bool isOpen() const { return this->opened; }
  render::RenderView present(float frameDelta);
};

} // namespace celeste::game
