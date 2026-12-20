#include "engine/render/forward_pass.h"

#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/mesh_instance.h"
#include "engine/render/render_space.h"
#include "engine/render/render_target.h"
#include "engine/render/renderer3d.h"

namespace celeste::render {

void Forward3DPass::execute(RenderContext &context) {
  const RenderSpace &space = context.space;
  RenderLighting lighting = space.getLighting();

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = 0.004f;
  clear.g = 0.005f;
  clear.b = 0.008f;
  clear.a = 1.0f;
  clear.depth = true;

  this->renderer.begin(context.commandList, this->target.getHandle(), clear,
                       context.views.view3D, lighting);

  for (const MeshInstance *instance : space.getMeshInstances()) {
    if (instance == nullptr || !instance->isVisible())
      continue;
    if (instance->getMesh() == nullptr || instance->getMaterial() == nullptr)
      continue;

    this->renderer.draw(*instance->getMesh(), *instance->getMaterial(),
                        instance->getTransform(), instance->castsShadow());
  }

  this->renderer.end();
}

} // namespace celeste::render
