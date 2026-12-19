#pragma once

#include "engine/render/lighting.h"
#include "engine/render/render_view.h"

#include <vector>

class CanvasItem;
class MeshInstance;

class RenderSpace {
private:
  std::vector<CanvasItem *> canvasItems;
  std::vector<MeshInstance *> meshInstances;
  std::vector<DirectionalLight *> lights;

  View2D view2D;
  RenderView view3D;
  Vec3 ambientLight{0.25f, 0.25f, 0.3f};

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

  const View2D &getView2D() const { return this->view2D; }
  void setView2D(const View2D &view) { this->view2D = view; }

  const RenderView &getView3D() const { return this->view3D; }
  void setView3D(const RenderView &view) { this->view3D = view; }

  void setAmbientLight(const Vec3 &ambient) { this->ambientLight = ambient; }
  const Vec3 &getAmbientLight() const { return this->ambientLight; }

  RenderLighting getLighting() const;
};
