#pragma once

#include "engine/core/camera3d.h"
#include "engine/math/vec.h"
#include "engine/render/mesh_instance.h"
#include "engine/render/render_view.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Material;
class RenderWorld;
}

namespace celeste::game {

struct MountainPose {
  math::Vec3 position;
  math::Vec3 target;
};

// 标题和 Overworld 共用的山体场景：负责资源挂载、相机运镜和雾效。
class MountainBackdrop {
private:
  enum class CameraMode {
    OrbitCenter,
    Ease,
    OrbitTarget,
    Hold,
  };

  core::Camera3D camera;
  CameraMode cameraMode = CameraMode::OrbitCenter;

  float orbitAngle = 0.0f;
  math::Vec3 orbitTarget{0.0f, 7.0f, 0.0f};

  MountainPose easeFrom;
  MountainPose easeTarget;
  float easeElapsed = 0.0f;
  float easeDuration = 0.0f;
  bool orbitTargetAfterEase = false;

  render::MeshInstance mountainInstance;
  render::MeshInstance mountainWallInstance;
  render::MeshInstance skyboxInstance;
  render::MeshInstance buildingsInstance;
  render::MeshInstance fogFarInstance;
  render::MeshInstance fogNearInstance;

  const render::Material *mountainMaterials[3] = {};
  const render::Material *buildingsMaterials[3] = {};
  const render::Material *skyboxMaterials[3] = {};
  const render::Material *fogFarMaterials[3] = {};
  int stateIndex = 0;

  float fogAngle = 0.0f;
  bool loaded = false;
  bool opened = false;

  MountainPose currentPose() const;
  float computeDuration(const MountainPose &to) const;
  void updateCamera(float delta);
  void updateOrbitCenter(float delta);
  void updateEase(float delta);
  void updateOrbitTarget(float delta);
  void applyState();

public:
  MountainBackdrop();

  void load(asset::AssetScope &assets);

  void open(render::RenderWorld &world);

  void close();

  bool isOpen() const { return this->opened; }

  // 对应原版 MountainState：0 夜晚、1 黄昏、2 紫夜；3（Farewell）复用 0 的贴图。
  void setState(int state);

  render::View3D present(float frameDelta);

  // 将世界坐标投影到 1920x1080 逻辑画面，用于 Overworld 的 3D 标记。
  bool projectToScreen(const math::Vec3 &world, float &screenX,
                       float &screenY) const;

  void orbitAroundCenter();

  void snapTo(const MountainPose &pose);

  // duration <= 0 时按原版 MountainRenderer 的距离/角度规则计算时长，返回本次时长。
  float easeTo(const MountainPose &pose, float duration = -1.0f,
               bool orbitTarget = false);

  bool isAnimating() const { return this->cameraMode == CameraMode::Ease; }
};

} // namespace celeste::game
