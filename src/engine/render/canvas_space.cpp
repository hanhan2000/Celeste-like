#include "engine/render/canvas_space.h"

#include <algorithm>

namespace celeste::render {

void CanvasSpace::add(CanvasItem *item) {
  if (item == nullptr)
    return;

  if (std::find(this->items.begin(), this->items.end(), item) !=
      this->items.end())
    return;

  this->items.push_back(item);
}

void CanvasSpace::remove(CanvasItem *item) {
  this->items.erase(std::remove(this->items.begin(), this->items.end(), item),
                    this->items.end());
}

void CanvasSpace::addLight(PointLight2D *light) {
  if (light == nullptr)
    return;

  if (std::find(this->lights.begin(), this->lights.end(), light) !=
      this->lights.end())
    return;

  this->lights.push_back(light);
}

void CanvasSpace::removeLight(PointLight2D *light) {
  this->lights.erase(
      std::remove(this->lights.begin(), this->lights.end(), light),
      this->lights.end());
}

void CanvasSpace::addOccluder(LightOccluder2D *occluder) {
  if (occluder == nullptr)
    return;

  if (std::find(this->occluders.begin(), this->occluders.end(), occluder) !=
      this->occluders.end())
    return;

  this->occluders.push_back(occluder);
}

void CanvasSpace::removeOccluder(LightOccluder2D *occluder) {
  this->occluders.erase(
      std::remove(this->occluders.begin(), this->occluders.end(), occluder),
      this->occluders.end());
}

RenderLighting2D CanvasSpace::getLighting() const {
  RenderLighting2D lighting;
  lighting.darkness = this->lightingDarkness;

  for (const PointLight2D *light : this->lights) {
    if (light == nullptr || !light->isVisible())
      continue;
    if (lighting.lights.size() >=
        static_cast<std::size_t>(MAX_POINT_LIGHTS_2D))
      break;
    if (light->getIntensity() <= 0.0f || light->getColor().a <= 0.0f ||
        light->getEndRadius() <= 0.0f)
      continue;

    lighting.lights.push_back(PointLight2DData{
        .position = light->getPosition(),
        .color = light->getColor(),
        .intensity = light->getIntensity(),
        .startRadius = light->getStartRadius(),
        .endRadius = light->getEndRadius(),
        .blendMode = light->getBlendMode(),
        .castShadows = light->castsShadows(),
        .shadowMode = light->getShadowMode(),
    });
  }

  bool needsShadows = false;
  for (const PointLight2DData &light : lighting.lights)
    needsShadows |= light.castShadows;
  if (!needsShadows)
    return lighting;

  for (const LightOccluder2D *occluder : this->occluders) {
    if (occluder == nullptr || !occluder->isVisible())
      continue;

    const std::vector<LightOccluderEdge> &edges = occluder->getEdges();
    lighting.occluderEdges.insert(lighting.occluderEdges.end(), edges.begin(),
                                  edges.end());
  }

  return lighting;
}

} // namespace celeste::render
