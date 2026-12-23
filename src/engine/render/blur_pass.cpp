#include "engine/render/blur_pass.h"

#include "engine/render/render_feature.h"
#include "engine/render/descriptor_set_arena.h"
#include "engine/render/render_target.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

namespace celeste::render {

bool BlurPass::create(rhi::RenderDevice &device,
                      const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("uTexture", 0, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  layout.pushConstants = rhi::PushConstantRangeDesc{
      .blockName = "PushConstants",
      .stages = rhi::ShaderStageMask::AllGraphics,
      .offset = 0,
      .size = 128,
  };
  if (!this->shader.loadFullscreen(
          device, assetRoot + "/shaders/post/blur.frag", layout)) {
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
  pipelineDesc.target.colorFormat = rhi::TextureFormat::RGBA16F;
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

bool BlurPass::create(RenderFeatureInit &init) {
  return this->create(init.device, init.assetRoot);
}

void BlurPass::destroy() {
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

void BlurPass::record(rhi::CommandList &commandList,
                      DescriptorSetArena &descriptorSets,
                      const RenderTargetRef &source,
                      const RenderTargetRef &target, bool horizontal) const {
  if (!this->pipeline || !target.handle || !target.colorTexture ||
      !source.colorTexture)
    return;

  const float step[4] = {
      horizontal ? 1.0f / static_cast<float>(target.width) : 0.0f,
      horizontal ? 0.0f : 1.0f / static_cast<float>(target.height), 0.0f,
      0.0f};

  rhi::RenderPassDesc passDesc;
  passDesc.target = target.handle;
  passDesc.colorLoad = rhi::LoadOp::Load;
  passDesc.colorStore = rhi::StoreOp::Store;
  commandList.beginRenderPass(passDesc);
  commandList.bindPipeline(this->pipeline);

  rhi::DescriptorSetDesc setDesc;
  setDesc.layout = this->shader.getDescriptorSetLayout(0);
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      0, rhi::TextureSamplerBinding{source.colorTexture, source.sampler}});
  const rhi::DescriptorSetHandle set = descriptorSets.create(setDesc);
  if (!set) {
    commandList.endRenderPass();
    return;
  }

  commandList.bindVertexBuffer(0, this->vertexBuffer);
  commandList.bindDescriptorSet(0, set);
  commandList.pushConstants(rhi::ShaderStageMask::AllGraphics, 0, step,
                            sizeof(step));
  commandList.draw(4);
  commandList.endRenderPass();
}

} // namespace celeste::render
