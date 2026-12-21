#include "engine/render/composite_pass.h"

#include "engine/render/render_target.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <cstdint>

namespace celeste::render {

using namespace celeste::math;

namespace {

struct CompositePushConstants {
  float background[4];
  int32_t flags[4];
  float glow[4];
};

} // namespace

bool CompositePass::create(rhi::RenderDevice &device,
                           const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {
      {"uScene3D", 0},
      {"uCanvas2D", 1},
      {"uGlow", 2},
  };
  layout.pushConstantSize = sizeof(CompositePushConstants);
  if (!this->shader.load(device, assetRoot + "/shaders/composite.vert",
                         assetRoot + "/shaders/composite.frag", layout)) {
    this->destroy();
    return false;
  }

  const float vertices[] = {
      -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
  };
  const rhi::BufferDesc vertexDesc{sizeof(vertices), rhi::BufferUsage::Vertex,
                                   false};
  this->vertexBuffer = device.createBuffer(vertexDesc, vertices);

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shader.getHandle();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{sizeof(float) * 2, {{0, rhi::VertexFormat::Float2, 0}}};
  pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
  pipelineDesc.blend = rhi::BlendMode::None;
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA8;
  pipelineDesc.hasColor = true;
  pipelineDesc.hasDepth = false;
  this->pipeline = device.createPipeline(pipelineDesc);

  if (!this->vertexBuffer || !this->pipeline) {
    this->destroy();
    return false;
  }

  return true;
}

void CompositePass::destroy() {
  if (this->device != nullptr) {
    if (this->pipeline)
      this->device->destroyPipeline(this->pipeline);
    if (this->vertexBuffer)
      this->device->destroyBuffer(this->vertexBuffer);
  }
  this->shader.destroy();
  this->device = nullptr;
  this->pipeline = {};
  this->vertexBuffer = {};
}

void CompositePass::record(rhi::CommandList &commandList,
                           const RenderTargetRef &finalTarget,
                           const RenderTargetRef *scene3D,
                           const RenderTargetRef *canvas2D,
                           const RenderTargetRef *glow,
                           const math::Vec3 &background,
                           const PostProcessConfig &postProcess) const {
  if (!this->pipeline || !finalTarget.handle)
    return;

  commandList.beginRenderTarget(finalTarget.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);

  const bool hasScene3D = scene3D != nullptr && scene3D->colorTexture;
  const bool hasGlow = hasScene3D && glow != nullptr && glow->colorTexture;
  const bool hasCanvas2D = canvas2D != nullptr && canvas2D->colorTexture;

  if (!hasScene3D && !hasCanvas2D)
    return;

  const RenderTargetRef &sceneSource = hasScene3D ? *scene3D : *canvas2D;
  const RenderTargetRef &canvasSource = hasCanvas2D ? *canvas2D : sceneSource;
  const RenderTargetRef &glowSource = hasGlow ? *glow : canvasSource;

  commandList.bindTexture(0, sceneSource.colorTexture);
  commandList.bindSampler(0, sceneSource.sampler);
  commandList.bindTexture(1, canvasSource.colorTexture);
  commandList.bindSampler(1, canvasSource.sampler);
  commandList.bindTexture(2, glowSource.colorTexture);
  commandList.bindSampler(2, glowSource.sampler);

  CompositePushConstants push{};
  push.background[0] = background.x;
  push.background[1] = background.y;
  push.background[2] = background.z;
  push.background[3] = 1.0f;
  push.flags[0] = hasScene3D ? 1 : 0;
  push.flags[1] = hasGlow ? 1 : 0;
  push.flags[2] = hasCanvas2D ? 1 : 0;
  push.glow[0] = postProcess.glowThreshold;
  push.glow[1] = postProcess.glowStrength;
  commandList.setPushConstants(&push, sizeof(push));

  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
