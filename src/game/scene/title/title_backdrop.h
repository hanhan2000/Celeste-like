#pragma once

#include "engine/render/mesh_instance.h"
#include "game/render/mountain_camera.h"

class AssetScope;
class RenderSpace;

enum class TitleBackdropMode {
  Logo,
  Menu,
};

class TitleBackdrop {
private:
  MountainCamera mountainCamera;

  MeshInstance mountainInstance;
  MeshInstance mountainWallInstance;
  MeshInstance skyboxInstance;
  MeshInstance buildingsInstance;
  MeshInstance fogFarInstance;
  MeshInstance fogNearInstance;

  float fogAngle = 0.0f;

public:
  void open(AssetScope &assets, RenderSpace &space);
  void setMode(TitleBackdropMode mode);
  void present(RenderSpace &space, float frameDelta);
};
