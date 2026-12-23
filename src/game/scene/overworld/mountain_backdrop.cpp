#include "game/scene/overworld/mountain_backdrop.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/transform.h"
#include "engine/math/quat.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/render_world.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float VIEW_WIDTH = 1920.0f;
constexpr float VIEW_HEIGHT = 1080.0f;

constexpr float FOV_Y = 45.0f * 3.14159265f / 180.0f;
constexpr float NEAR_PLANE = 0.25f;
constexpr float FAR_PLANE = 50.0f;

constexpr float ORBIT_RADIUS = 15.0f;
constexpr float ORBIT_HEIGHT = 3.0f;
constexpr float ORBIT_ANGULAR_SPEED = 0.1f;
constexpr float POSITION_DAMPING_BASE = 0.1f;
constexpr float ORBIT_LOOK_AT_Y = 7.0f;

constexpr float SKYBOX_Y_OFFSET = 5.0f;
constexpr float SKYBOX_Y_SCALE = 1.1f;
constexpr float FOG_ROTATE_SPEED = 0.01f;

constexpr const char *MOUNTAIN_MESH_PATH = "models/mountain.obj";
constexpr const char *MOUNTAIN_MATERIAL_PATHS[3] = {
    "materials/mountain.json",
    "materials/mountain_1.json",
    "materials/mountain_2.json",
};
constexpr const char *MOUNTAIN_WALL_MESH_PATH = "models/mountain_wall.obj";
constexpr const char *SKYBOX_MESH_PATH = "models/skybox.obj";
constexpr const char *SKYBOX_MATERIAL_PATHS[3] = {
    "materials/skybox.json",
    "materials/skybox_1.json",
    "materials/skybox_2.json",
};
constexpr const char *BUILDINGS_MESH_PATH = "models/buildings.obj";
constexpr const char *BUILDINGS_MATERIAL_PATHS[3] = {
    "materials/buildings.json",
    "materials/buildings_1.json",
    "materials/buildings_2.json",
};
constexpr const char *FOG_FAR_MESH_PATH = "models/fog_far.obj";
constexpr const char *FOG_FAR_MATERIAL_PATHS[3] = {
    "materials/fog_far.json",
    "materials/fog_far_1.json",
    "materials/fog_far_2.json",
};
constexpr const char *FOG_NEAR_MESH_PATH = "models/fog_near.obj";
constexpr const char *FOG_NEAR_MATERIAL_PATH = "materials/fog_near.json";

float angleDiff(float from, float to) {
  float diff = std::fmod(to - from + 3.14159265f, 6.2831853f);
  if (diff < 0.0f)
    diff += 6.2831853f;
  return diff - 3.14159265f;
}

float horizontalAngle(const Vec3 &from, const Vec3 &to) {
  return std::atan2(to.z - from.z, to.x - from.x);
}

// 原版 MountainRenderer.GetBetween：绕世界 Y 轴按极角与半径插值。
Vec3 arcBetween(const Vec3 &from, const Vec3 &to, float t) {
  const float fromAngle = std::atan2(from.z, from.x);
  const float toAngle = std::atan2(to.z, to.x);
  const float angle = fromAngle + angleDiff(fromAngle, toAngle) * t;
  const float fromRadius = std::hypot(from.x, from.z);
  const float toRadius = std::hypot(to.x, to.z);
  const float radius = fromRadius + (toRadius - fromRadius) * t;
  return {std::cos(angle) * radius, from.y + (to.y - from.y) * t,
          std::sin(angle) * radius};
}

} // namespace

MountainBackdrop::MountainBackdrop() {
  this->camera.setUp({0.0f, 1.0f, 0.0f});
  this->camera.setFovY(FOV_Y);
  this->camera.setPlanes(NEAR_PLANE, FAR_PLANE);

  this->orbitAngle = 3.14159265f * 0.5f;
  this->camera.setPosition(
      {std::cos(this->orbitAngle) * ORBIT_RADIUS, ORBIT_HEIGHT,
       std::sin(this->orbitAngle) * ORBIT_RADIUS});
  this->camera.setTarget(this->orbitTarget);
}

void MountainBackdrop::load(AssetScope &assets) {
  if (this->loaded)
    return;

  auto setInstance = [](MeshInstance &instance, Mesh *mesh,
                        const Material *material) {
    if (mesh == nullptr || material == nullptr)
      return;
    instance.setMesh(mesh);
    instance.setMaterial(material);
    instance.setCastShadow(false);
  };

  Mesh *mountainMesh = assets.load<Mesh>(MOUNTAIN_MESH_PATH);
  Mesh *mountainWallMesh = assets.load<Mesh>(MOUNTAIN_WALL_MESH_PATH);
  Mesh *skyboxMesh = assets.load<Mesh>(SKYBOX_MESH_PATH);
  Mesh *buildingsMesh = assets.load<Mesh>(BUILDINGS_MESH_PATH);
  Mesh *fogFarMesh = assets.load<Mesh>(FOG_FAR_MESH_PATH);
  Mesh *fogNearMesh = assets.load<Mesh>(FOG_NEAR_MESH_PATH);

  for (int i = 0; i < 3; i++) {
    this->mountainMaterials[i] =
        assets.load<Material>(MOUNTAIN_MATERIAL_PATHS[i]);
    this->buildingsMaterials[i] =
        assets.load<Material>(BUILDINGS_MATERIAL_PATHS[i]);
    this->skyboxMaterials[i] =
        assets.load<Material>(SKYBOX_MATERIAL_PATHS[i]);
    this->fogFarMaterials[i] =
        assets.load<Material>(FOG_FAR_MATERIAL_PATHS[i]);
  }
  for (int i = 1; i < 3; i++) {
    if (this->mountainMaterials[i] == nullptr)
      this->mountainMaterials[i] = this->mountainMaterials[0];
    if (this->buildingsMaterials[i] == nullptr)
      this->buildingsMaterials[i] = this->buildingsMaterials[0];
    if (this->skyboxMaterials[i] == nullptr)
      this->skyboxMaterials[i] = this->skyboxMaterials[0];
    if (this->fogFarMaterials[i] == nullptr)
      this->fogFarMaterials[i] = this->fogFarMaterials[0];
  }
  Material *fogNearMaterial = assets.load<Material>(FOG_NEAR_MATERIAL_PATH);

  setInstance(this->mountainInstance, mountainMesh,
              this->mountainMaterials[0]);
  setInstance(this->mountainWallInstance, mountainWallMesh,
              this->mountainMaterials[0]);
  setInstance(this->skyboxInstance, skyboxMesh, this->skyboxMaterials[0]);
  setInstance(this->buildingsInstance, buildingsMesh,
              this->buildingsMaterials[0]);
  setInstance(this->fogFarInstance, fogFarMesh, this->fogFarMaterials[0]);
  setInstance(this->fogNearInstance, fogNearMesh, fogNearMaterial);
  this->loaded = true;
}

void MountainBackdrop::applyState() {
  const Material *mountain = this->mountainMaterials[this->stateIndex];
  if (mountain == nullptr)
    mountain = this->mountainMaterials[0];
  const Material *buildings = this->buildingsMaterials[this->stateIndex];
  if (buildings == nullptr)
    buildings = this->buildingsMaterials[0];
  const Material *skybox = this->skyboxMaterials[this->stateIndex];
  if (skybox == nullptr)
    skybox = this->skyboxMaterials[0];
  const Material *fogFar = this->fogFarMaterials[this->stateIndex];
  if (fogFar == nullptr)
    fogFar = this->fogFarMaterials[0];

  this->mountainInstance.setMaterial(mountain);
  this->mountainWallInstance.setMaterial(mountain);
  this->buildingsInstance.setMaterial(buildings);
  this->skyboxInstance.setMaterial(skybox);
  this->fogFarInstance.setMaterial(fogFar);
}

void MountainBackdrop::setState(int state) {
  int normalized = state % 3;
  if (normalized < 0)
    normalized += 3;
  if (this->stateIndex == normalized)
    return;
  this->stateIndex = normalized;
  this->applyState();
}

void MountainBackdrop::open(RenderWorld &space) {
  if (this->opened || !this->loaded)
    return;

  this->mountainInstance.attach(space);
  this->mountainWallInstance.attach(space);
  this->skyboxInstance.attach(space);
  this->buildingsInstance.attach(space);
  this->fogFarInstance.attach(space);
  this->fogNearInstance.attach(space);
  this->opened = true;
}

void MountainBackdrop::close() {
  this->mountainInstance.detach();
  this->mountainWallInstance.detach();
  this->skyboxInstance.detach();
  this->buildingsInstance.detach();
  this->fogFarInstance.detach();
  this->fogNearInstance.detach();
  this->opened = false;
}

MountainPose MountainBackdrop::currentPose() const {
  return MountainPose{this->camera.getPosition(), this->camera.getTarget()};
}

float MountainBackdrop::computeDuration(const MountainPose &to) const {
  const MountainPose from = this->currentPose();
  const float angle = std::abs(
      angleDiff(horizontalAngle(from.position, from.target),
                horizontalAngle(to.position, to.target)));
  const float distance = (from.position - to.position).length();
  const float duration =
      std::max(angle * 0.5f, static_cast<float>(std::sqrt(distance) / 3.0)) *
      0.7f;
  return std::clamp(duration, 0.3f, 1.1f);
}

void MountainBackdrop::orbitAroundCenter() {
  const Vec3 &position = this->camera.getPosition();
  this->orbitAngle = std::atan2(position.z, position.x);
  this->cameraMode = CameraMode::OrbitCenter;
}

void MountainBackdrop::snapTo(const MountainPose &pose) {
  this->camera.setPosition(pose.position);
  this->camera.setTarget(pose.target);
  this->cameraMode = CameraMode::Hold;
}

float MountainBackdrop::easeTo(const MountainPose &pose, float duration,
                               bool orbitTarget) {
  this->easeFrom = this->currentPose();
  this->easeTarget = pose;
  this->easeElapsed = 0.0f;
  this->easeDuration = duration > 0.0f ? duration : this->computeDuration(pose);
  this->orbitTargetAfterEase = orbitTarget;
  this->cameraMode = CameraMode::Ease;
  return this->easeDuration;
}

void MountainBackdrop::updateOrbitCenter(float delta) {
  this->orbitAngle -= ORBIT_ANGULAR_SPEED * delta;

  const Vec3 orbitPosition{
      std::cos(this->orbitAngle) * ORBIT_RADIUS,
      ORBIT_HEIGHT,
      std::sin(this->orbitAngle) * ORBIT_RADIUS,
  };
  const Vec3 &position = this->camera.getPosition();
  const float factor = 1.0f - std::pow(POSITION_DAMPING_BASE, delta);
  this->camera.setPosition(position + (orbitPosition - position) * factor);
  this->camera.setTarget(this->orbitTarget);
}

void MountainBackdrop::updateEase(float delta) {
  this->easeElapsed += delta;
  const float percent = std::clamp(this->easeElapsed / this->easeDuration, 0.0f, 1.0f);
  const float eased = std::sin(percent * 3.14159265f * 0.5f);

  this->camera.setPosition(
      arcBetween(this->easeFrom.position, this->easeTarget.position, eased));
  this->camera.setTarget(
      arcBetween(this->easeFrom.target, this->easeTarget.target, eased));

  if (percent < 1.0f)
    return;

  this->snapTo(this->easeTarget);
  if (!this->orbitTargetAfterEase)
    return;

  const Vec3 &position = this->camera.getPosition();
  this->orbitAngle =
      std::atan2(position.z - this->easeTarget.target.z,
                 position.x - this->easeTarget.target.x);
  this->orbitTarget = this->easeTarget.target;
  this->cameraMode = CameraMode::OrbitTarget;
}

void MountainBackdrop::updateOrbitTarget(float delta) {
  const Vec3 &target = this->orbitTarget;
  const Vec3 &position = this->camera.getPosition();
  const float radius = std::hypot(position.x - target.x, position.z - target.z);

  this->orbitAngle -= ORBIT_ANGULAR_SPEED * delta;
  const Vec3 orbitPosition{
      target.x + std::cos(this->orbitAngle) * radius,
      position.y,
      target.z + std::sin(this->orbitAngle) * radius,
  };
  const float factor = 1.0f - std::pow(POSITION_DAMPING_BASE, delta);
  this->camera.setPosition(position + (orbitPosition - position) * factor);
  this->camera.setTarget(target);
}

void MountainBackdrop::updateCamera(float delta) {
  switch (this->cameraMode) {
  case CameraMode::OrbitCenter:
    this->updateOrbitCenter(delta);
    return;
  case CameraMode::Ease:
    this->updateEase(delta);
    return;
  case CameraMode::OrbitTarget:
    this->updateOrbitTarget(delta);
    return;
  case CameraMode::Hold:
    return;
  }
}

View3D MountainBackdrop::present(float frameDelta) {
  if (!this->opened)
    return {};

  this->updateCamera(frameDelta);
  // 原版只在绕山体旋转或强制时显示近雾；章节选关只用远雾。
  this->fogNearInstance.setVisible(this->cameraMode == CameraMode::OrbitCenter);

  View3D view;
  const float aspect = VIEW_WIDTH / VIEW_HEIGHT;
  view.view = this->camera.getViewMatrix();
  view.projection = this->camera.getProjectionMatrix(aspect);
  view.position = this->camera.getPosition();

  Transform3D skyboxTransform;
  skyboxTransform.setPosition(
      {view.position.x,
       view.position.y + SKYBOX_Y_OFFSET - view.position.y * SKYBOX_Y_SCALE,
       view.position.z});
  this->skyboxInstance.setTransform(skyboxTransform);

  this->fogAngle -= frameDelta * FOG_ROTATE_SPEED;
  Transform3D fogTransform;
  fogTransform.setRotation(
      Quat::fromAxisAngle({0.0f, 1.0f, 0.0f}, this->fogAngle));
  this->fogFarInstance.setTransform(fogTransform);
  this->fogNearInstance.setTransform(fogTransform);
  return view;
}

bool MountainBackdrop::projectToScreen(const Vec3 &world, float &screenX,
                                       float &screenY) const {
  const float aspect = VIEW_WIDTH / VIEW_HEIGHT;
  const Mat4 viewProjection =
      this->camera.getProjectionMatrix(aspect) * this->camera.getViewMatrix();
  const float *m = viewProjection.data();

  const float clipX =
      m[0] * world.x + m[4] * world.y + m[8] * world.z + m[12];
  const float clipY =
      m[1] * world.x + m[5] * world.y + m[9] * world.z + m[13];
  const float clipW =
      m[3] * world.x + m[7] * world.y + m[11] * world.z + m[15];
  if (clipW <= 0.0001f)
    return false;

  screenX = (clipX / clipW * 0.5f + 0.5f) * VIEW_WIDTH;
  screenY = (0.5f - clipY / clipW * 0.5f) * VIEW_HEIGHT;
  return true;
}

} // namespace celeste::game
