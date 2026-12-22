#pragma once

#include "engine/render/light2d.h"

#include <vector>

namespace celeste::render {

class CanvasItem;

class CanvasSpace {
private:
  std::vector<CanvasItem *> items;
  std::vector<PointLight2D *> lights;
  std::vector<LightOccluder2D *> occluders;
  float lightingDarkness = 0.0f;

public:
  void add(CanvasItem *item);
  void remove(CanvasItem *item);

  const std::vector<CanvasItem *> &getItems() const {
    return this->items;
  }

  void addLight(PointLight2D *light);
  void removeLight(PointLight2D *light);
  void addOccluder(LightOccluder2D *occluder);
  void removeOccluder(LightOccluder2D *occluder);

  void setLightingDarkness(float darkness) {
    this->lightingDarkness = darkness;
  }
  float getLightingDarkness() const { return this->lightingDarkness; }

  RenderLighting2D getLighting() const;
};

} // namespace celeste::render
