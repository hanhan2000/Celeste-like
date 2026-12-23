#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/opengl/opengl_device.h"

#include <cstdint>
#include <span>
#include <variant>
#include <vector>

namespace celeste::rhi::opengl {

class OpenGLCommandList final : public CommandList {
public:
  struct BeginRenderPassCommand {
    RenderPassDesc desc;
  };

  struct EndRenderPassCommand {};

  struct SetViewportCommand {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
  };

  struct ScissorCommand {
    bool enabled = false;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
  };

  struct BindPipelineCommand {
    PipelineHandle pipeline;
  };

  struct BindVertexBufferCommand {
    std::uint32_t binding = 0;
    BufferHandle buffer;
    std::uint64_t offset = 0;
  };

  struct BindIndexBufferCommand {
    BufferHandle buffer;
    std::uint64_t offset = 0;
    IndexFormat format = IndexFormat::UInt32;
  };

  struct BindDescriptorSetCommand {
    std::uint32_t set = 0;
    DescriptorSetHandle descriptorSet;
    std::vector<std::uint32_t> dynamicOffsets;
  };

  struct PushConstantsCommand {
    ShaderStageMask stages = ShaderStageMask::AllGraphics;
    std::uint32_t offset = 0;
    std::vector<std::uint8_t> data;
  };

  struct DrawCommand {
    std::uint32_t vertexCount = 0;
    std::uint32_t firstVertex = 0;
  };

  struct DrawIndexedCommand {
    std::uint32_t indexCount = 0;
    std::uint32_t firstIndex = 0;
  };

  struct UpdateBufferCommand {
    BufferHandle buffer;
    std::uint64_t offset = 0;
    std::vector<std::uint8_t> data;
  };

  using Command =
      std::variant<BeginRenderPassCommand, EndRenderPassCommand,
                   SetViewportCommand, ScissorCommand, BindPipelineCommand,
                   BindVertexBufferCommand, BindIndexBufferCommand,
                   BindDescriptorSetCommand, PushConstantsCommand, DrawCommand,
                   DrawIndexedCommand, UpdateBufferCommand>;

private:
  OpenGLDevice &device;
  GLuint pushConstantBuffer = 0;
  bool recording = false;

  std::vector<Command> commands;

public:
  explicit OpenGLCommandList(OpenGLDevice &device);
  ~OpenGLCommandList() override;

  void replay();

  void begin() override;
  void end() override;

  void beginRenderPass(const RenderPassDesc &desc) override;
  void endRenderPass() override;

  void setViewport(int x, int y, int width, int height) override;
  void enableScissor(int x, int y, int width, int height) override;
  void disableScissor() override;

  void bindPipeline(PipelineHandle pipeline) override;

  void bindVertexBuffer(std::uint32_t binding, BufferHandle buffer,
                        std::uint64_t offset = 0) override;
  void bindIndexBuffer(BufferHandle buffer, std::uint64_t offset = 0,
                       IndexFormat format = IndexFormat::UInt32) override;

  void bindDescriptorSet(
      std::uint32_t set, DescriptorSetHandle descriptorSet,
      std::span<const std::uint32_t> dynamicOffsets = {}) override;

  void pushConstants(ShaderStageMask stages, std::uint32_t offset,
                     const void *data, std::uint32_t size) override;

  void draw(std::uint32_t vertexCount,
            std::uint32_t firstVertex = 0) override;

  void drawIndexed(std::uint32_t indexCount,
                   std::uint32_t firstIndex = 0) override;

  void updateBuffer(BufferHandle buffer, std::uint64_t offset,
                    const void *data, std::uint64_t size) override;

  void transitionTexture(TextureHandle texture, ResourceState before,
                         ResourceState after) override;
};

} // namespace celeste::rhi::opengl
