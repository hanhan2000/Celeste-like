#pragma once

#include "engine/rhi/types.h"

#include <span>

namespace celeste::rhi {

class CommandList {
public:
  virtual ~CommandList() = default;

  virtual void begin() = 0;
  virtual void end() = 0;

  virtual void beginRenderPass(const RenderPassDesc &desc) = 0;
  virtual void endRenderPass() = 0;

  virtual void setViewport(int x, int y, int width, int height) = 0;
  virtual void enableScissor(int x, int y, int width, int height) = 0;
  virtual void disableScissor() = 0;

  virtual void bindPipeline(PipelineHandle pipeline) = 0;

  virtual void bindVertexBuffer(std::uint32_t binding, BufferHandle buffer,
                                std::uint64_t offset = 0) = 0;

  virtual void bindIndexBuffer(BufferHandle buffer, std::uint64_t offset = 0,
                               IndexFormat format = IndexFormat::UInt32) = 0;

  virtual void bindDescriptorSet(
      std::uint32_t set, DescriptorSetHandle descriptorSet,
      std::span<const std::uint32_t> dynamicOffsets = {}) = 0;

  virtual void pushConstants(ShaderStageMask stages, std::uint32_t offset,
                             const void *data, std::uint32_t size) = 0;

  virtual void draw(std::uint32_t vertexCount,
                    std::uint32_t firstVertex = 0) = 0;

  virtual void drawIndexed(std::uint32_t indexCount,
                           std::uint32_t firstIndex = 0) = 0;

  virtual void updateBuffer(BufferHandle buffer, std::uint64_t offset,
                            const void *data, std::uint64_t size) = 0;

  virtual void transitionTexture(TextureHandle texture,
                                 ResourceState before,
                                 ResourceState after) = 0;
};

} // namespace celeste::rhi
