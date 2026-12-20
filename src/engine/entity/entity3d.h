#pragma once

#include "engine/entity/entity.h"
#include "engine/render/mesh_instance.h"

namespace celeste::entity {

class Entity3D : public Entity, public render::MeshInstance {
private:
  void bind(scene::Scene &scene) override;

public:
  Entity3D() = default;
  ~Entity3D() override = default;
};

} // namespace celeste::entity
