#include "engine/render/render_space.h"

#include <algorithm>

void RenderSpace::addCanvasItem(CanvasItem *item) {
  if (item == nullptr)
    return;

  if (std::find(this->canvasItems.begin(), this->canvasItems.end(), item) !=
      this->canvasItems.end())
    return;

  this->canvasItems.push_back(item);
}

void RenderSpace::removeCanvasItem(CanvasItem *item) {
  this->canvasItems.erase(
      std::remove(this->canvasItems.begin(), this->canvasItems.end(), item),
      this->canvasItems.end());
}

void RenderSpace::addMeshInstance(MeshInstance *instance) {
  if (instance == nullptr)
    return;

  if (std::find(this->meshInstances.begin(), this->meshInstances.end(),
                instance) != this->meshInstances.end())
    return;

  this->meshInstances.push_back(instance);
}

void RenderSpace::removeMeshInstance(MeshInstance *instance) {
  this->meshInstances.erase(
      std::remove(this->meshInstances.begin(), this->meshInstances.end(),
                  instance),
      this->meshInstances.end());
}

void RenderSpace::addLight(DirectionalLight *light) {
  if (light == nullptr)
    return;

  if (std::find(this->lights.begin(), this->lights.end(), light) !=
      this->lights.end())
    return;

  this->lights.push_back(light);
}

void RenderSpace::removeLight(DirectionalLight *light) {
  this->lights.erase(
      std::remove(this->lights.begin(), this->lights.end(), light),
      this->lights.end());
}

RenderLighting RenderSpace::getLighting() const {
  RenderLighting lighting;
  lighting.ambient = this->ambientLight;

  for (const DirectionalLight *light : this->lights) {
    if (light == nullptr)
      continue;

    lighting.lightDirection = light->getDirection().normalized();
    lighting.lightColor =
        light->getColor() * light->getIntensity();
    lighting.hasDirectional = true;
    lighting.castShadow = light->castsShadow();
    break;
  }

  return lighting;
}
