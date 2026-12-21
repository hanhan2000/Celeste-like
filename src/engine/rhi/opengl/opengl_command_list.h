#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/opengl/opengl_device.h"

namespace celeste::rhi::opengl {

class OpenGLCommandList final : public CommandList {
private:
  OpenGLDevice &device;

  PipelineHandle pipeline;
  BufferHandle vertexBuffer;
  BufferHandle indexBuffer;
  RenderTargetHandle renderTarget;

  void applyPipelineState(const OpenGLPipeline &pipeline);
  void applyVertexLayout(const OpenGLPipeline &pipeline);

public:
  explicit OpenGLCommandList(OpenGLDevice &device);

  void begin() override;
  void end() override;

  void beginRenderTarget(RenderTargetHandle target,
                         const ClearDesc &clear) override;
  void endRenderTarget() override;
  void transitionRenderTarget(RenderTargetHandle target,
                              ResourceState before,
                              ResourceState after) override;
  void setViewport(int x, int y, int width, int height) override;
  void enableScissor(int x, int y, int width, int height) override;
  void disableScissor() override;

  void bindPipeline(PipelineHandle pipeline) override;
  void bindVertexBuffer(BufferHandle buffer) override;
  void bindIndexBuffer(BufferHandle buffer,
                       IndexFormat format = IndexFormat::UInt32) override;
  void bindUniformBuffer(uint32_t slot, BufferHandle buffer) override;
  void bindTexture(uint32_t slot, TextureHandle texture) override;
  void bindSampler(uint32_t slot, SamplerHandle sampler) override;
  void setPushConstants(const void *data, uint32_t size) override;

  void draw(uint32_t vertexCount, uint32_t firstVertex = 0) override;
  void drawIndexed(uint32_t indexCount, uint32_t firstIndex = 0) override;

  void updateBuffer(BufferHandle buffer, uint64_t offset, const void *data,
                    uint64_t size) override;
};

} // namespace celeste::rhi::opengl
