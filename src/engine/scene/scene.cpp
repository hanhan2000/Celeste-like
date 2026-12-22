#include "engine/scene/scene.h"

#include "engine/render/canvas_extractor.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/mesh_instance.h"
#include "engine/scene/scene_manager.h"

#include <utility>

namespace celeste::scene {

using namespace celeste::render;

Scene::Scene(render::ViewportConfig uiViewport, int uiLayoutView) {
  this->uiLayer.setViewport(uiViewport);
  this->uiLayer.setLayoutView(uiLayoutView);
  this->addRenderLayer();
}

ProcessMode Scene::resolveProcessMode(ProcessMode mode) const {
  return celeste::scene::resolveProcessMode(mode, this->processMode);
}

void Scene::updateFixed(double fixedDt) {
  const ProcessMode mode = this->resolveProcessMode(this->processMode);
  if (!allowsProcess(mode, false))
    return;

  this->onFixedUpdate(fixedDt);
  this->physicsSpace.step(static_cast<float>(fixedDt));
  this->onPostFixedUpdate(fixedDt);
}

void Scene::updateFrame(const core::FrameInfo &frame) {
  const bool paused =
      this->context != nullptr &&
      this->context->getSceneManager().isPaused();
  const ProcessMode mode = this->resolveProcessMode(this->processMode);

  if (allowsProcess(mode, paused)) {
    if (this->cutscenePlayer != nullptr)
      this->cutscenePlayer->update(frame.realDelta);

    this->onUpdate(frame);
  }

  if (this->layers != nullptr)
    this->layers->update(frame.realDelta, paused, mode);
}

void Scene::buildFrame(const core::FrameInfo &frame,
                       RenderFramePacket &packet) {
  if (this->layers != nullptr)
    this->layers->commit();

  this->present(frame);

  if (this->layers != nullptr)
    this->layers->commit();

  for (WorldView &view : this->views)
    view.cameraEffects.update(frame);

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

    View2D renderView = view.view2D;
    ViewZoom renderZoom = view.zoom;
    view.cameraEffects.apply(renderView, renderZoom);

    ViewPacket viewPacket;
    viewPacket.worldIndex = worldIndex;
    viewPacket.viewport = view.viewport;
    viewPacket.renderMode = view.renderMode;
    viewPacket.renderScale = view.renderScale;
    viewPacket.view2D = renderView;
    viewPacket.view3D = view.view3D;
    viewPacket.zoom = renderZoom;
    viewPacket.background = view.background;

    if (view.layers.empty()) {
      ViewLayerPacket fallback;
      fallback.scene3D = view.settings.render3D;
      if (!fallback.scene3D &&
          this->defaultRenderLayer >= 0 &&
          static_cast<std::size_t>(this->defaultRenderLayer) <
              this->renderLayers.size()) {
        extractCanvasSpace(
            this->renderLayers[this->defaultRenderLayer]->getCanvasSpace(),
            renderView, view.viewport.pixelSnap, fallback.canvas);
      }
      viewPacket.layers.push_back(std::move(fallback));
    } else {
      for (const ViewLayer &layer : view.layers) {
        ViewLayerPacket layerPacket;
        layerPacket.postProcess = layer.postProcess;

        if (layer.source == ViewLayerSource::Scene3D) {
          layerPacket.scene3D = true;
          viewPacket.layers.push_back(std::move(layerPacket));
          continue;
        }

        if (layer.renderLayer < 0 ||
            static_cast<std::size_t>(layer.renderLayer) >=
                this->renderLayers.size())
          continue;

        const RenderLayer &renderLayer =
            *this->renderLayers[static_cast<std::size_t>(layer.renderLayer)];
        if (!renderLayer.isVisible())
          continue;

        extractCanvasSpace(renderLayer.getCanvasSpace(), renderView,
                           view.viewport.pixelSnap, layerPacket.canvas);
        viewPacket.layers.push_back(std::move(layerPacket));
      }
    }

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

int Scene::addRenderLayer() {
  this->renderLayers.push_back(std::make_unique<RenderLayer>());
  return static_cast<int>(this->renderLayers.size()) - 1;
}

RenderLayer &Scene::getRenderLayer(int index) {
  return *this->renderLayers.at(static_cast<std::size_t>(index));
}

const RenderLayer &Scene::getRenderLayer(int index) const {
  return *this->renderLayers.at(static_cast<std::size_t>(index));
}

void Scene::setDefaultRenderLayer(int index) {
  if (index < 0 || static_cast<std::size_t>(index) >= this->renderLayers.size())
    return;

  this->defaultRenderLayer = index;
}

CanvasSpace &Scene::getCanvasSpace() {
  if (this->renderLayers.empty())
    this->addRenderLayer();

  return this->getRenderLayer(this->defaultRenderLayer).getCanvasSpace();
}

const CanvasSpace &Scene::getCanvasSpace() const {
  return this->getRenderLayer(this->defaultRenderLayer).getCanvasSpace();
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
