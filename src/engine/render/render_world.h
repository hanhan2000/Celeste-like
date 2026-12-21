#pragma once

#include "engine/render/canvas_space.h"
#include "engine/render/lighting.h"
#include "engine/math/vec.h"

#include <vector>

namespace celeste::render {

class MeshInstance;
class DirectionalLight;

class RenderWorld {
private:
  CanvasSpace canvas;
  std::vector<MeshInstance *> meshInstances;
  std::vector<DirectionalLight *> lights;
  math::Vec3 ambientLight{0.25f, 0.25f, 0.3f};

public:
  CanvasSpace &getCanvasSpace() { return this->canvas; }
  const CanvasSpace &getCanvasSpace() const { return this->canvas; }

  void addMeshInstance(MeshInstance *instance);
  void removeMeshInstance(MeshInstance *instance);

  void addLight(DirectionalLight *light);
  void removeLight(DirectionalLight *light);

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
