#include "engine/render/forward_pass.h"

#include "engine/render/material.h"
#include "engine/render/mesh.h"
#include "engine/render/mesh_instance.h"
#include "engine/render/render_space.h"
#include "engine/render/render_target.h"
#include "engine/render/renderer3d.h"

void Forward3DPass::execute(RenderContext &context) {
  if (context.target3D == nullptr)
    return;

  const RenderSpace &space = context.space;
  if (space.getMeshInstances().empty())
    return;

  context.target3D->bind();

  RenderView view = space.getView3D();
  RenderLighting lighting = space.getLighting();
  this->renderer.begin(view, lighting);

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
