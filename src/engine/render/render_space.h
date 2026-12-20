#pragma once

#include "engine/render/lighting.h"

#include <vector>

namespace celeste::render {

class CanvasItem;
class MeshInstance;

class RenderSpace {
private:
  std::vector<CanvasItem *> canvasItems;
  std::vector<MeshInstance *> meshInstances;
  std::vector<DirectionalLight *> lights;

  math::Vec3 ambientLight{0.25f, 0.25f, 0.3f};

public:
  void addCanvasItem(CanvasItem *item);
  void removeCanvasItem(CanvasItem *item);

  void addMeshInstance(MeshInstance *instance);
  void removeMeshInstance(MeshInstance *instance);

  void addLight(DirectionalLight *light);
  void removeLight(DirectionalLight *light);

  const std::vector<CanvasItem *> &getCanvasItems() const {
    return this->canvasItems;
  }

  const std::vector<MeshInstance *> &getMeshInstances() const {
    return this->meshInstances;
  }

  void setAmbientLight(const math::Vec3 &ambient) {
    this->ambientLight = ambient;
  }
  const math::Vec3 &getAmbientLight() const { return this->ambientLight; }

  RenderLighting getLighting() const;
};

} // namespace celeste::render
