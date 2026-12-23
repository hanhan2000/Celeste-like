#include "engine/render/layer_composite_pass.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/render/descriptor_set_arena.h"

namespace celeste::render {

bool LayerCompositePass::create(rhi::RenderDevice &device,
                                const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("uBase", 0, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
      descriptorBinding("uLayer", 1, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  if (!this->shader.loadFullscreen(
          device, assetRoot + "/shaders/post/layer_composite.frag", layout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shader.getHandle();
  pipelineDesc.layout = this->shader.getLayout();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{
          .bindings = {{0, sizeof(float) * 2,
                        rhi::VertexInputRate::PerVertex}},
          .attributes = {{0, 0, rhi::VertexFormat::Float2, 0}},
      };
  pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
  pipelineDesc.blend = rhi::BlendMode::None;
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.target.hasColor = true;
  pipelineDesc.target.colorFormat = rhi::TextureFormat::RGBA8;
  pipelineDesc.target.hasDepth = false;
  this->pipeline = device.createPipeline(pipelineDesc);

  const float vertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                            -1.0f, 1.0f,  1.0f, 1.0f};
  rhi::BufferDesc vertexDesc;
  vertexDesc.size = sizeof(vertices);
  vertexDesc.usage = rhi::BufferUsage::Vertex;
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
                                DescriptorSetArena &descriptorSets,
                                const RenderTargetRef &base,
                                const RenderTargetRef &layer,
                                const RenderTargetRef &target) const {
  if (!this->pipeline || !target.handle || !base.colorTexture ||
      !layer.colorTexture)
    return;

  rhi::RenderPassDesc passDesc;
  passDesc.target = target.handle;
  passDesc.colorLoad = rhi::LoadOp::Load;
  passDesc.colorStore = rhi::StoreOp::Store;
  commandList.beginRenderPass(passDesc);
  commandList.bindPipeline(this->pipeline);

  rhi::DescriptorSetDesc setDesc;
  setDesc.layout = this->shader.getDescriptorSetLayout(0);
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      0, rhi::TextureSamplerBinding{base.colorTexture, base.sampler}});
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      1, rhi::TextureSamplerBinding{layer.colorTexture, layer.sampler}});
  const rhi::DescriptorSetHandle set = descriptorSets.create(setDesc);
  if (!set) {
    commandList.endRenderPass();
    return;
  }
  commandList.bindVertexBuffer(0, this->vertexBuffer);
  commandList.bindDescriptorSet(0, set);
  commandList.draw(4);
  commandList.endRenderPass();
}

} // namespace celeste::render
