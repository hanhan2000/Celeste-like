#include "engine/render/blur_pass.h"

#include "engine/render/render_target.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

namespace celeste::render {

BlurPass::BlurPass(RenderTarget &source, RenderTarget &horizontal,
                   RenderTarget &vertical)
    : source(source), horizontal(horizontal), vertical(vertical) {}

BlurPass::~BlurPass() { this->destroy(); }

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

bool BlurPass::create(rhi::RenderDevice &device, const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {{"uTexture", 0}};
  layout.pushConstantSize = 16;
  if (!this->shader.load(device, assetRoot + "/shaders/post/quad.vert",
                         assetRoot + "/shaders/post/blur.frag", layout)) {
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

  const float vertices[] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  const rhi::BufferDesc vertexDesc{sizeof(vertices), rhi::BufferUsage::Vertex,
                                   false};
  this->vertexBuffer = device.createBuffer(vertexDesc, vertices);

  if (!this->pipeline || !this->vertexBuffer) {
    this->destroy();
    return false;
  }

  return true;
}

void BlurPass::execute(RenderContext &context) {
  if (!this->pipeline)
    return;

  rhi::CommandList &commandList = context.commandList;

  const float horizontalStep[4] = {
      1.0f / static_cast<float>(this->horizontal.getWidth()), 0.0f, 0.0f, 0.0f};
  commandList.beginRenderTarget(this->horizontal.getHandle(), rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);
  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindTexture(0, this->source.getColorTextureHandle());
  commandList.bindSampler(0, this->source.getSampler());
  commandList.setPushConstants(horizontalStep, sizeof(horizontalStep));
  commandList.draw(4);
  commandList.endRenderTarget();

  const float verticalStep[4] = {
      0.0f, 1.0f / static_cast<float>(this->vertical.getHeight()), 0.0f, 0.0f};
  commandList.beginRenderTarget(this->vertical.getHandle(), rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);
  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindTexture(0, this->horizontal.getColorTextureHandle());
  commandList.bindSampler(0, this->horizontal.getSampler());
  commandList.setPushConstants(verticalStep, sizeof(verticalStep));
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
