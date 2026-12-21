#pragma once

#include "engine/render/blend_mode.h"
#include "engine/render/color.h"
#include "engine/render/shader.h"
#include "engine/render/vertex2d.h"
#include "engine/rhi/types.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
class CommandList;
} // namespace celeste::rhi

namespace celeste::render {

class RenderTarget;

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
    uint32_t indexOffset = 0;
    uint32_t indexCount = 0;
    int depth = 0;
    ClipState clip;
  };

  static constexpr size_t MAX_VERTICES = 16384;
  static constexpr size_t MAX_INDICES = 24576;

  rhi::RenderDevice *device = nullptr;
  rhi::PipelineHandle alphaPipeline;
  rhi::PipelineHandle additivePipeline;
  rhi::BufferHandle vertexBuffer;
  rhi::BufferHandle indexBuffer;
  rhi::TextureHandle whiteTexture;
  rhi::SamplerHandle whiteSampler;
  rhi::CommandList *commandList = nullptr;

  std::vector<GpuVertex2D> vertices;
  std::vector<uint32_t> indices;
  std::vector<Batch2D> batches;

  Shader shader;

  int screenWidth = 0;
  int screenHeight = 0;

  BlendMode blendMode = BlendMode::Alpha;

  ClipState currentClip;

  void ensureCapacity(size_t vertexCount, size_t indexCount);

  void pushBatch(rhi::TextureHandle texture, rhi::SamplerHandle sampler,
                 int depth);

  void pushQuad(rhi::TextureHandle texture, rhi::SamplerHandle sampler, float x,
                float y, float width, float height, float uStart, float vStart,
                float uEnd, float vEnd, const Color &color, int depth);

public:
  bool create(rhi::RenderDevice &device, const std::string &vertexPath,
              const std::string &fragmentPath);

  void destroy();

  void begin(rhi::CommandList &commandList, int screenWidth, int screenHeight);

  void setBlendMode(BlendMode blendMode);

  void flush();

  void enableScissor(int x, int y, int width, int height);

  void disableScissor();

  void draw(rhi::TextureHandle texture, rhi::SamplerHandle sampler, float x,
            float y, float width, float height,
            const Color &color = Color::WHITE, int depth = 0);

  void drawRect(float x, float y, float width, float height,
                const Color &color = Color::WHITE, int depth = 0);

  void drawTriangles(std::span<const Vertex2D> vertices, int depth = 0);

  void drawFrame(const RenderTarget &target, float x, float y, float width,
                 float height, int depth = 0);

  void drawRegion(rhi::TextureHandle texture, rhi::SamplerHandle sampler,
                  float x, float y, float width, float height, float uStart,
                  float vStart, float uEnd, float vEnd,
                  const Color &color = Color::WHITE, int depth = 0);

  void drawRegionRotated(rhi::TextureHandle texture, rhi::SamplerHandle sampler,
                         float centerX, float centerY, float width,
                         float height, float angle, float uStart, float vStart,
                         float uEnd, float vEnd,
                         const Color &color = Color::WHITE, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                const Color &color = Color::WHITE, int depth = 0);
};

} // namespace celeste::render
