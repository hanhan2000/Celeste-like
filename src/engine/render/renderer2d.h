#pragma once

#include "engine/render/blend_mode.h"
#include "engine/render/canvas_display_list.h"
#include "engine/render/render_constants.h"
#include "engine/render/render_target.h"
#include "engine/render/render_view.h"
#include "engine/render/shader.h"
#include "engine/render/viewport.h"
#include "engine/rhi/types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::render {

class DescriptorSetArena;
class RenderResourceManager;

struct CanvasRenderContext {
  CanvasTransform transform;
  CanvasTransform topLevelTransform;
  PixelRect clipRect;
};

CanvasRenderContext makeCanvasRenderContext(const View2D &view,
                                            const PixelRect &destination,
                                            bool pixelSnap,
                                            float snapScale = 1.0f);

class Renderer2D {
private:
  struct ClipState {
    bool enabled = false;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool operator==(const ClipState &other) const = default;
  };

  struct GpuVertex2D {
    float x, y;
    float u, v;
    float r, g, b, a;
  };

  struct Batch2D {
    rhi::TextureHandle texture;
    rhi::SamplerHandle sampler;
    std::uint32_t indexOffset = 0;
    std::uint32_t indexCount = 0;
    int depth = 0;
    bool silhouette = false;
    ClipState clip;
    rhi::PipelineHandle customPipeline;
    rhi::DescriptorSetLayoutHandle setLayout;
    std::array<float, 4> materialParams{};
  };

  struct CustomMaterialPipeline {
    Shader shader;
    rhi::PipelineHandle alphaPipeline;
    rhi::PipelineHandle additivePipeline;
    bool valid = false;
  };

  static constexpr std::size_t MAX_VERTICES = 16384;
  static constexpr std::size_t MAX_INDICES = 24576;

  rhi::RenderDevice *device = nullptr;
  rhi::PipelineHandle alphaPipeline;
  rhi::PipelineHandle premultipliedPipeline;
  rhi::PipelineHandle additivePipeline;
  rhi::PipelineHandle silhouettePipeline;
  std::array<rhi::BufferHandle, MAX_FRAMES_IN_FLIGHT> vertexBuffers{};
  std::array<rhi::BufferHandle, MAX_FRAMES_IN_FLIGHT> indexBuffers{};
  rhi::TextureHandle whiteTexture;
  rhi::SamplerHandle whiteSampler;
  Shader shader;
  Shader silhouetteShader;

  std::unordered_map<std::string, std::unique_ptr<CustomMaterialPipeline>>
      customMaterials;

  std::vector<GpuVertex2D> vertices;
  std::vector<std::uint32_t> indices;
  std::vector<Batch2D> batches;

  struct CustomPipelineBinding {
    rhi::PipelineHandle pipeline;
    rhi::DescriptorSetLayoutHandle setLayout;
  };

  CustomPipelineBinding getCustomMaterialPipeline(
      const std::string &vertexPath, const std::string &fragmentPath,
      BlendMode blendMode);

  void resetBatchState();
  void flushBatchChunk(rhi::CommandList &commandList,
                       DescriptorSetArena &descriptorSets,
                       rhi::BufferHandle vertexBuffer,
                       rhi::BufferHandle indexBuffer, BlendMode blendMode,
                       int targetWidth, int targetHeight);

public:
  bool create(rhi::RenderDevice &device, const std::string &vertexPath,
              const std::string &fragmentPath,
              const std::string &silhouetteFragmentPath);

  void destroy();

  void recordDisplayList(rhi::CommandList &commandList,
                         DescriptorSetArena &descriptorSets,
                         const RenderResourceManager &resources,
                         const CanvasDisplayList &list,
                         const CanvasRenderContext &context, int targetWidth,
                         int targetHeight, std::uint32_t frameSlot);

  void recordTargetRegion(rhi::CommandList &commandList,
                          DescriptorSetArena &descriptorSets,
                          const RenderTargetRef &target,
                          const PixelRect &destination, float u0, float v0,
                          float u1, float v1, int targetWidth, int targetHeight,
                          std::uint32_t frameSlot,
                          rhi::BlendMode blendMode = rhi::BlendMode::Alpha);
};

} // namespace celeste::render
