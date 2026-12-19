#pragma once

#include "engine/core/transform.h"

class RenderSpace;
class Mesh;
class Material;

class MeshInstance {
private:
  RenderSpace *space = nullptr;

  const Mesh *mesh = nullptr;
  const Material *material = nullptr;
  Transform3D transform;

  bool visible = true;
  bool castShadow = true;

public:
  MeshInstance() = default;
  ~MeshInstance();

  MeshInstance(const MeshInstance &) = delete;
  MeshInstance &operator=(const MeshInstance &) = delete;

  void attach(RenderSpace &space);
  void detach();

  void setMesh(const Mesh *mesh) { this->mesh = mesh; }
  void setMaterial(const Material *material) { this->material = material; }
  void setTransform(const Transform3D &transform) {
    this->transform = transform;
  }
  void setVisible(bool visible) { this->visible = visible; }
  void setCastShadow(bool castShadow) { this->castShadow = castShadow; }

  const Mesh *getMesh() const { return this->mesh; }
  const Material *getMaterial() const { return this->material; }
  const Transform3D &getTransform() const { return this->transform; }
  bool isVisible() const { return this->visible; }
  bool castsShadow() const { return this->castShadow; }
};
