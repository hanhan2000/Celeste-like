#include "engine/scene/scene.h"

#include "engine/render/canvas_extractor.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/mesh_instance.h"

#include <utility>

namespace celeste::scene {

using namespace celeste::render;

Scene::Scene(render::ViewportConfig uiViewport, int uiLayoutView) {
  this->uiLayer.setViewport(uiViewport);
  this->uiLayer.setLayoutView(uiLayoutView);
}

void Scene::step(double dt) {
  if (this->cutscenePlayer != nullptr)
    this->cutscenePlayer->update(static_cast<float>(dt));

  this->onUpdate(dt);

  if (this->layers != nullptr)
    this->layers->update(dt);

  this->physicsSpace.step(static_cast<float>(dt));
  this->postPhysics(dt);
}

void Scene::buildFrame(const core::FrameInfo &frame,
                       RenderFramePacket &packet) {
  if (this->layers != nullptr)
    this->layers->commit();

  this->present(frame);

  if (this->layers != nullptr)
    this->layers->commit();

  this->extractFrame(packet);
}

void Scene::extractFrame(RenderFramePacket &packet) const {
  WorldPacket world;
  world.lighting = this->renderWorld.getLighting();

  for (const MeshInstance *instance : this->renderWorld.getMeshInstances()) {
    if (instance == nullptr || !instance->isVisible())
      continue;

    const Mesh *mesh = instance->getMesh();
    const Material *material = instance->getMaterial();
    if (mesh == nullptr || material == nullptr)
      continue;

    world.meshes.push_back(MeshDrawPacket{
        .mesh = mesh->getRenderResourceId(),
        .material = material->getRenderResourceId(),
        .model = instance->getTransform().getModelMatrix(),
        .castShadow = instance->castsShadow(),
    });
  }

  const int worldIndex = static_cast<int>(packet.worlds.size());
  packet.worlds.push_back(std::move(world));

  for (const WorldView &view : this->views) {
    if (view.world != &this->renderWorld)
      continue;

    ViewPacket viewPacket;
    viewPacket.worldIndex = worldIndex;
    viewPacket.viewport = view.viewport;
    viewPacket.view2D = view.view2D;
    viewPacket.view3D = view.view3D;
    viewPacket.zoom = view.zoom;
    viewPacket.render3D = view.settings.render3D;
    viewPacket.postProcess = view.settings.postProcess;
    viewPacket.background = view.background;

    extractCanvasSpace(this->renderWorld.getCanvasSpace(), view.view2D,
                       view.viewport.pixelSnap, viewPacket.worldCanvas);
    packet.views.push_back(std::move(viewPacket));
  }

  CanvasLayerPacket ui;
  ui.layoutView = this->uiLayer.getLayoutView();
  ui.view = this->uiLayer.getView();
  ui.viewport = this->uiLayer.getViewport();
  ui.visible = this->uiLayer.isVisible();
  extractCanvasSpace(this->uiLayer.getCanvasSpace(), ui.view,
                     ui.viewport.pixelSnap, ui.displayList);
  packet.layers.push_back(std::move(ui));
}

SceneLayerStack &Scene::getLayers() {
  if (this->layers == nullptr)
    this->layers = std::make_unique<SceneLayerStack>(*this, *this->context);

  return *this->layers;
}

cutscene::CutscenePlayer &Scene::getCutscenePlayer() {
  if (this->cutscenePlayer == nullptr)
    this->cutscenePlayer =
        std::make_unique<cutscene::CutscenePlayer>(this->context->getInputRouter());

  return *this->cutscenePlayer;
}

bool Scene::playCutscene(std::unique_ptr<cutscene::Cutscene> cutscene) {
  return this->getCutscenePlayer().play(std::move(cutscene));
}

void Scene::skipCutscene() {
  if (this->cutscenePlayer != nullptr)
    this->cutscenePlayer->skip();
}

bool Scene::isCutscenePlaying() const {
  return this->cutscenePlayer != nullptr &&
         this->cutscenePlayer->isPlaying();
}

} // namespace celeste::scene
