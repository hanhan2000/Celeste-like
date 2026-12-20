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
};

} // namespace

CompositePass::CompositePass(RenderTarget *scene3D, RenderTarget &canvas2D,
                             Vec3 background)
    : scene3D(scene3D), canvas2D(canvas2D), background(background) {}

CompositePass::~CompositePass() { this->destroy(); }

bool CompositePass::create(rhi::RenderDevice &device,
                           const std::string &assetRoot) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {{"uScene3D", 0}, {"uCanvas2D", 1}};
  layout.pushConstantSize = 32;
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

void CompositePass::execute(RenderContext &context) {
  if (context.finalTarget == nullptr || !this->pipeline)
    return;

  rhi::CommandList &commandList = context.commandList;
  const bool hasScene3D = this->scene3D != nullptr;
  commandList.beginRenderTarget(context.finalTarget->getHandle(),
                                rhi::ClearDesc{});
  commandList.bindPipeline(this->pipeline);

  commandList.bindTexture(0, hasScene3D
                                 ? this->scene3D->getColorTextureHandle()
                                 : this->canvas2D.getColorTextureHandle());
  commandList.bindSampler(0, hasScene3D ? this->scene3D->getSampler()
                                        : this->canvas2D.getSampler());
  commandList.bindTexture(1, this->canvas2D.getColorTextureHandle());
  commandList.bindSampler(1, this->canvas2D.getSampler());

  CompositePushConstants push{};
  push.background[0] = this->background.x;
  push.background[1] = this->background.y;
  push.background[2] = this->background.z;
  push.background[3] = 1.0f;
  push.flags[0] = hasScene3D ? 1 : 0;
  commandList.setPushConstants(&push, sizeof(push));

  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.draw(4);
  commandList.endRenderTarget();
}

} // namespace celeste::render
