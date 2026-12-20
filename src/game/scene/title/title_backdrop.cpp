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

void TitleBackdrop::open(AssetScope &assets, RenderSpace &space) {
  auto mount = [&assets, &space](MeshInstance &instance, const char *meshPath,
                                 const char *materialPath) {
    Mesh *mesh = assets.load<Mesh>(meshPath);
    Material *material = assets.load<Material>(materialPath);
    if (mesh == nullptr || material == nullptr)
      return;

    instance.setMesh(mesh);
    instance.setMaterial(material);
    instance.setCastShadow(false);
    instance.attach(space);
  };

  mount(this->mountainInstance, MOUNTAIN_MESH_PATH, MOUNTAIN_MATERIAL_PATH);
  mount(this->mountainWallInstance, MOUNTAIN_WALL_MESH_PATH,
        MOUNTAIN_MATERIAL_PATH);
  mount(this->skyboxInstance, SKYBOX_MESH_PATH, SKYBOX_MATERIAL_PATH);
  mount(this->buildingsInstance, BUILDINGS_MESH_PATH, BUILDINGS_MATERIAL_PATH);
  mount(this->fogFarInstance, FOG_FAR_MESH_PATH, FOG_FAR_MATERIAL_PATH);
  mount(this->fogNearInstance, FOG_NEAR_MESH_PATH, FOG_NEAR_MATERIAL_PATH);
}

void TitleBackdrop::setMode(TitleBackdropMode mode) {
  if (mode == TitleBackdropMode::Menu)
    this->mountainCamera.snapToMenu();
  else
    this->mountainCamera.snapToTitle();
}

RenderView TitleBackdrop::present(float frameDelta) {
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
