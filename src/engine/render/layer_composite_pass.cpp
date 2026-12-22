#include "engine/render/layer_composite_pass.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

namespace celeste::render {

bool LayerCompositePass::create(rhi::RenderDevice &device,
                                const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {{"uBase", 0}, {"uLayer", 1}};
  if (!this->shader.load(device, assetRoot + "/shaders/post/quad.vert",
                         assetRoot + "/shaders/post/layer_composite.frag",
                         layout)) {
    this->destroy();
    return false;
  }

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

  const float vertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                            -1.0f, 1.0f,  1.0f, 1.0f};
  const rhi::BufferDesc vertexDesc{sizeof(vertices), rhi::BufferUsage::Vertex,
                                   false};
  this->vertexBuffer = device.createBuffer(vertexDesc, vertices);

  if (!this->pipeline || !this->vertexBuffer) {
    this->destroy();
    return false;
  }

  return true;
}

void LayerCompositePass::destroy() {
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

void LayerCompositePass::record(rhi::CommandList &commandList,
                                const RenderTargetRef &base,
                                const RenderTargetRef &layer,
                                const RenderTargetRef &target) const {
  if (!this->pipeline || !target.handle || !base.colorTexture ||
      !layer.colorTexture)
    return;

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);
  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindTexture(0, base.colorTexture);
  commandList.bindSampler(0, base.sampler);
  commandList.bindTexture(1, layer.colorTexture);
  commandList.bindSampler(1, layer.sampler);
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
