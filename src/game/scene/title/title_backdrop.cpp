#include "game/scene/title/title_backdrop.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/transform.h"
#include "engine/math/quat.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/render_space.h"

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float VIEW_WIDTH = 1920.0f;
constexpr float VIEW_HEIGHT = 1080.0f;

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

constexpr float SKYBOX_Y_OFFSET = 5.0f;
constexpr float SKYBOX_Y_SCALE = 1.1f;
constexpr float FOG_ROTATE_SPEED = 0.01f;

} // namespace

void TitleBackdrop::load(AssetScope &assets) {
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

void TitleBackdrop::open(RenderSpace &space) {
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

void TitleBackdrop::close() {
  this->mountainInstance.detach();
  this->mountainWallInstance.detach();
  this->skyboxInstance.detach();
  this->buildingsInstance.detach();
  this->fogFarInstance.detach();
  this->fogNearInstance.detach();
  this->opened = false;
}

RenderView TitleBackdrop::present(float frameDelta) {
  if (!this->opened)
    return {};

  this->mountainCamera.update(frameDelta);

  const RenderView view =
      this->mountainCamera.getView(VIEW_WIDTH / VIEW_HEIGHT);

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
