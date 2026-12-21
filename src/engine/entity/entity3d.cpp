#include "engine/entity/entity3d.h"

#include "engine/scene/scene.h"

namespace celeste::entity {

void Entity3D::bind(scene::Scene &scene) {
  this->scene = &scene;
  this->attach(scene.getRenderWorld());
  this->onAttach();
}

} // namespace celeste::entity
