#include "engine/render/mesh_instance.h"

#include "engine/render/render_space.h"

namespace celeste::render {

MeshInstance::~MeshInstance() { this->detach(); }

void MeshInstance::attach(RenderSpace &space) {
  if (this->space == &space)
    return;

  this->detach();
  this->space = &space;
  space.addMeshInstance(this);
}

void MeshInstance::detach() {
  if (this->space == nullptr)
    return;

  this->space->removeMeshInstance(this);
  this->space = nullptr;
}

} // namespace celeste::render
