#include "engine/render/blur_pass.h"

#include "engine/render/render_feature.h"
#include "engine/render/render_target.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

namespace celeste::render {

bool BlurPass::create(rhi::RenderDevice &device,
                      const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {{"uTexture", 0}};
  layout.pushConstantSize = 16;
  if (!this->shader.loadFullscreen(
          device, assetRoot + "/shaders/post/blur.frag", layout)) {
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
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA16F;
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
                      const RenderTargetRef &source,
                      const RenderTargetRef &target, bool horizontal) const {
  if (!this->pipeline || !target.handle || !target.colorTexture ||
      !source.colorTexture)
    return;

  const float step[4] = {
      horizontal ? 1.0f / static_cast<float>(target.width) : 0.0f,
      horizontal ? 0.0f : 1.0f / static_cast<float>(target.height), 0.0f,
      0.0f};

  commandList.beginRenderTarget(target.handle, rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);
  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindTexture(0, source.colorTexture);
  commandList.bindSampler(0, source.sampler);
  commandList.setPushConstants(step, sizeof(step));
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
