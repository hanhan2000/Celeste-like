#include "engine/render/render_world.h"

#include "engine/render/lighting.h"
#include "engine/render/mesh_instance.h"

#include <algorithm>

namespace celeste::render {

void RenderWorld::addMeshInstance(MeshInstance *instance) {
  if (instance == nullptr)
    return;

  if (std::find(this->meshInstances.begin(), this->meshInstances.end(),
                instance) != this->meshInstances.end())
    return;

  this->meshInstances.push_back(instance);
}

void RenderWorld::removeMeshInstance(MeshInstance *instance) {
  this->meshInstances.erase(
      std::remove(this->meshInstances.begin(), this->meshInstances.end(),
                  instance),
      this->meshInstances.end());
}

void RenderWorld::addLight(DirectionalLight *light) {
  if (light == nullptr)
    return;

  if (std::find(this->lights.begin(), this->lights.end(), light) !=
      this->lights.end())
    return;

  this->lights.push_back(light);
}

void RenderWorld::removeLight(DirectionalLight *light) {
  this->lights.erase(
      std::remove(this->lights.begin(), this->lights.end(), light),
      this->lights.end());
}

RenderLighting RenderWorld::getLighting() const {
  RenderLighting lighting;
  lighting.ambient = this->ambientLight;

  for (const DirectionalLight *light : this->lights) {
    if (light == nullptr)
      continue;
    if (lighting.directionalLightCount >= MAX_DIRECTIONAL_LIGHTS)
      break;

    const int index = lighting.directionalLightCount++;
    DirectionalLightData &data = lighting.directionalLights[index];
    data.direction = light->getDirection().normalized();
    data.color = light->getColor() * light->getIntensity();
    data.castShadow = light->castsShadow();

    if (data.castShadow && lighting.shadowLightIndex < 0)
      lighting.shadowLightIndex = index;
  }

  return lighting;
}

} // namespace celeste::render
