#include "game/render/mountain_backdrop.h"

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
constexpr const char *MOUNTAIN_MATERIAL_PATH = "materials/mountain.json";
constexpr const char *MOUNTAIN_WALL_MESH_PATH = "models/mountain_wall.obj";
constexpr const char *SKYBOX_MESH_PATH = "models/skybox.obj";
constexpr const char *SKYBOX_MATERIAL_PATH = "materials/skybox.json";
constexpr const char *BUILDINGS_MESH_PATH = "models/buildings.obj";
constexpr const char *BUILDINGS_MATERIAL_PATH = "materials/buildings.json";
constexpr const char *FOG_FAR_MESH_PATH = "models/fog_far.obj";
constexpr const char *FOG_FAR_MATERIAL_PATH = "materials/fog_far.json";
constexpr const char *FOG_NEAR_MESH_PATH = "models/fog_near.obj";
constexpr const char *FOG_NEAR_MATERIAL_PATH = "materials/fog_near.json";

Vec3 lerpVec3(const Vec3 &from, const Vec3 &to, float t) {
  return from + (to - from) * t;
}

float angleDiff(float from, float to) {
  float diff = std::fmod(to - from + 3.14159265f, 6.2831853f);
  if (diff < 0.0f)
    diff += 6.2831853f;
  return diff - 3.14159265f;
}

float horizontalAngle(const Vec3 &from, const Vec3 &to) {
  return std::atan2(to.z - from.z, to.x - from.x);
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

  auto loadInstance = [&assets](MeshInstance &instance, const char *meshPath,
                                const char *materialPath) {
    Mesh *mesh = assets.load<Mesh>(meshPath);
    Material *material = assets.load<Material>(materialPath);
    if (mesh == nullptr || material == nullptr)
      return;

    instance.setMesh(mesh);
    instance.setMaterial(material);
    instance.setCastShadow(false);
  };

  loadInstance(this->mountainInstance, MOUNTAIN_MESH_PATH,
               MOUNTAIN_MATERIAL_PATH);
  loadInstance(this->mountainWallInstance, MOUNTAIN_WALL_MESH_PATH,
               MOUNTAIN_MATERIAL_PATH);
  loadInstance(this->skyboxInstance, SKYBOX_MESH_PATH, SKYBOX_MATERIAL_PATH);
  loadInstance(this->buildingsInstance, BUILDINGS_MESH_PATH,
               BUILDINGS_MATERIAL_PATH);
  loadInstance(this->fogFarInstance, FOG_FAR_MESH_PATH, FOG_FAR_MATERIAL_PATH);
  loadInstance(this->fogNearInstance, FOG_NEAR_MESH_PATH,
               FOG_NEAR_MATERIAL_PATH);
  this->loaded = true;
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

void MountainBackdrop::easeTo(const MountainPose &pose, float duration,
                              bool orbitTarget) {
  this->easeFrom = this->currentPose();
  this->easeTarget = pose;
  this->easeElapsed = 0.0f;
  this->easeDuration = duration > 0.0f ? duration : this->computeDuration(pose);
  this->orbitTargetAfterEase = orbitTarget;
  this->cameraMode = CameraMode::Ease;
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
      lerpVec3(this->easeFrom.position, this->easeTarget.position, eased));
  this->camera.setTarget(
      lerpVec3(this->easeFrom.target, this->easeTarget.target, eased));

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

} // namespace celeste::game
