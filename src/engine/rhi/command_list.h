#pragma once

#include "engine/rhi/types.h"

namespace celeste::rhi {

class CommandList {
public:
  virtual ~CommandList() = default;

  virtual void begin() = 0;
  virtual void end() = 0;

  virtual void beginRenderTarget(RenderTargetHandle target,
                                 const ClearDesc &clear) = 0;
  virtual void endRenderTarget() = 0;
  virtual void transitionRenderTarget(RenderTargetHandle target,
                                      ResourceState before,
                                      ResourceState after) = 0;
  virtual void setViewport(int x, int y, int width, int height) = 0;
  // 矩形使用渲染目标像素坐标，原点在左上角
  virtual void enableScissor(int x, int y, int width, int height) = 0;
  virtual void disableScissor() = 0;

  virtual void bindPipeline(PipelineHandle pipeline) = 0;
  virtual void bindVertexBuffer(BufferHandle buffer) = 0;
  virtual void bindIndexBuffer(BufferHandle buffer,
                               IndexFormat format = IndexFormat::UInt32) = 0;
  virtual void bindUniformBuffer(uint32_t slot, BufferHandle buffer) = 0;
  virtual void bindTexture(uint32_t slot, TextureHandle texture) = 0;
  virtual void bindSampler(uint32_t slot, SamplerHandle sampler) = 0;
  virtual void setPushConstants(const void *data, uint32_t size) = 0;

  virtual void draw(uint32_t vertexCount, uint32_t firstVertex = 0) = 0;
  virtual void drawIndexed(uint32_t indexCount,
                           uint32_t firstIndex = 0) = 0;

  virtual void updateBuffer(BufferHandle buffer, uint64_t offset,
                            const void *data, uint64_t size) = 0;
};

} // namespace celeste::rhi
