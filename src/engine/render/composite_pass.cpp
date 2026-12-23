#include "engine/render/composite_pass.h"

#include "engine/render/render_target.h"
#include "engine/render/descriptor_set_arena.h"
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
  layout.sets.push_back(ShaderSetLayout{{
      descriptorBinding("uScene3D", 0, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
      descriptorBinding("uCanvas2D", 1, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
      descriptorBinding("uGlow", 2, rhi::DescriptorType::SampledTexture,
                        rhi::ShaderStageMask::Fragment),
  }});
  layout.pushConstants = rhi::PushConstantRangeDesc{
      .blockName = "PushConstants",
      .stages = rhi::ShaderStageMask::AllGraphics,
      .offset = 0,
      .size = 128,
  };
  if (!this->shader.load(device, assetRoot + "/shaders/composite.vert",
                         assetRoot + "/shaders/composite.frag", layout)) {
    this->destroy();
    return false;
  }

  const float vertices[] = {
      -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
  };
  rhi::BufferDesc vertexDesc;
  vertexDesc.size = sizeof(vertices);
  vertexDesc.usage = rhi::BufferUsage::Vertex;
  this->vertexBuffer = device.createBuffer(vertexDesc, vertices);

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
                           DescriptorSetArena &descriptorSets,
                           const RenderTargetRef &finalTarget,
                           const RenderTargetRef *scene3D,
                           const RenderTargetRef *canvas2D,
                           const RenderTargetRef *glow,
                           const math::Vec3 &background,
                           const PostProcessConfig &postProcess) const {
  if (!this->pipeline || !finalTarget.handle)
    return;

  const bool hasScene3D = scene3D != nullptr && scene3D->colorTexture;
  const bool hasGlow = hasScene3D && glow != nullptr && glow->colorTexture;
  const bool hasCanvas2D = canvas2D != nullptr && canvas2D->colorTexture;

  if (!hasScene3D && !hasCanvas2D)
    return;

  const RenderTargetRef &sceneSource = hasScene3D ? *scene3D : *canvas2D;
  const RenderTargetRef &canvasSource = hasCanvas2D ? *canvas2D : sceneSource;
  const RenderTargetRef &glowSource = hasGlow ? *glow : canvasSource;

  rhi::RenderPassDesc passDesc;
  passDesc.target = finalTarget.handle;
  passDesc.colorLoad = rhi::LoadOp::Load;
  passDesc.colorStore = rhi::StoreOp::Store;
  commandList.beginRenderPass(passDesc);
  commandList.bindPipeline(this->pipeline);

  rhi::DescriptorSetDesc setDesc;
  setDesc.layout = this->shader.getDescriptorSetLayout(0);
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      0, rhi::TextureSamplerBinding{sceneSource.colorTexture,
                                    sceneSource.sampler}});
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      1, rhi::TextureSamplerBinding{canvasSource.colorTexture,
                                    canvasSource.sampler}});
  setDesc.entries.push_back(rhi::DescriptorSetEntry{
      2, rhi::TextureSamplerBinding{glowSource.colorTexture,
                                    glowSource.sampler}});
  const rhi::DescriptorSetHandle set = descriptorSets.create(setDesc);
  if (!set) {
    commandList.endRenderPass();
    return;
  }
  commandList.bindDescriptorSet(0, set);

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
  commandList.pushConstants(rhi::ShaderStageMask::AllGraphics, 0, &push,
                            sizeof(push));

  commandList.bindVertexBuffer(0, this->vertexBuffer);
  commandList.draw(4);
  commandList.endRenderPass();
}

} // namespace celeste::render
