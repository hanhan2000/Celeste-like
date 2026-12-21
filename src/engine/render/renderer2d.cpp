#include "engine/render/renderer2d.h"

#include "engine/render/render_target.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace celeste::render {

bool Renderer2D::create(rhi::RenderDevice &device,
                        const std::string &vertexPath,
                        const std::string &fragmentPath) {
  this->destroy();
  this->device = &device;

  ShaderLayout layout;
  layout.textures = {{"uTexture", 0}};
  layout.pushConstantSize = 16;
  if (!this->shader.load(device, vertexPath, fragmentPath, layout)) {
    this->destroy();
    return false;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = this->shader.getHandle();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{sizeof(GpuVertex2D),
                        {
                            {0, rhi::VertexFormat::Float2, 0},
                            {1, rhi::VertexFormat::Float2, 8},
                            {2, rhi::VertexFormat::Float4, 16},
                        }};
  pipelineDesc.topology = rhi::PrimitiveTopology::Triangles;
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.colorFormat = rhi::TextureFormat::RGBA8;
  pipelineDesc.hasColor = true;
  pipelineDesc.hasDepth = false;

  pipelineDesc.blend = rhi::BlendMode::Alpha;
  this->alphaPipeline = device.createPipeline(pipelineDesc);
  pipelineDesc.blend = rhi::BlendMode::Additive;
  this->additivePipeline = device.createPipeline(pipelineDesc);

  const rhi::BufferDesc vertexDesc{MAX_VERTICES * sizeof(GpuVertex2D),
                                   rhi::BufferUsage::Vertex, true};
  this->vertexBuffer = device.createBuffer(vertexDesc, nullptr);
  const rhi::BufferDesc indexDesc{MAX_INDICES * sizeof(uint32_t),
                                  rhi::BufferUsage::Index, true};
  this->indexBuffer = device.createBuffer(indexDesc, nullptr);

  const uint32_t whitePixel = 0xFFFFFFFFu;
  rhi::TextureDesc whiteDesc;
  whiteDesc.width = 1;
  whiteDesc.height = 1;
  whiteDesc.format = rhi::TextureFormat::RGBA8;
  this->whiteTexture = device.createTexture(whiteDesc, &whitePixel);

  rhi::SamplerDesc samplerDesc;
  samplerDesc.minFilter = rhi::Filter::Nearest;
  samplerDesc.magFilter = rhi::Filter::Nearest;
  samplerDesc.wrapU = rhi::WrapMode::ClampToEdge;
  samplerDesc.wrapV = rhi::WrapMode::ClampToEdge;
  this->whiteSampler = device.createSampler(samplerDesc);

  if (!this->alphaPipeline || !this->additivePipeline || !this->vertexBuffer ||
      !this->indexBuffer || !this->whiteTexture || !this->whiteSampler) {
    this->destroy();
    return false;
  }

  return true;
}

void Renderer2D::destroy() {
  if (this->device != nullptr) {
    if (this->alphaPipeline)
      this->device->destroyPipeline(this->alphaPipeline);
    if (this->additivePipeline)
      this->device->destroyPipeline(this->additivePipeline);
    if (this->vertexBuffer)
      this->device->destroyBuffer(this->vertexBuffer);
    if (this->indexBuffer)
      this->device->destroyBuffer(this->indexBuffer);
    if (this->whiteTexture)
      this->device->destroyTexture(this->whiteTexture);
    if (this->whiteSampler)
      this->device->destroySampler(this->whiteSampler);
  }

  this->shader.destroy();
  this->device = nullptr;
  this->alphaPipeline = {};
  this->additivePipeline = {};
  this->vertexBuffer = {};
  this->indexBuffer = {};
  this->whiteTexture = {};
  this->whiteSampler = {};
  this->commandList = nullptr;
  this->vertices.clear();
  this->indices.clear();
  this->batches.clear();
}

void Renderer2D::begin(rhi::CommandList &commandList, int screenWidth,
                       int screenHeight) {
  this->commandList = &commandList;
  this->screenWidth = screenWidth;
  this->screenHeight = screenHeight;
  this->blendMode = BlendMode::Alpha;
  this->currentClip = ClipState{};
}

void Renderer2D::setBlendMode(BlendMode blendMode) {
  if (this->blendMode == blendMode)
    return;

  this->flush();
  this->blendMode = blendMode;
}

void Renderer2D::ensureCapacity(size_t vertexCount, size_t indexCount) {
  if (this->vertices.size() + vertexCount > MAX_VERTICES ||
      this->indices.size() + indexCount > MAX_INDICES)
    this->flush();
}

void Renderer2D::pushBatch(rhi::TextureHandle texture,
                           rhi::SamplerHandle sampler, int depth) {
  if (!this->batches.empty() && this->batches.back().texture == texture &&
      this->batches.back().sampler == sampler &&
      this->batches.back().depth == depth &&
      this->batches.back().clip == this->currentClip)
    return;

  Batch2D batch;
  batch.texture = texture;
  batch.sampler = sampler;
  batch.depth = depth;
  batch.clip = this->currentClip;
  batch.indexOffset = static_cast<uint32_t>(this->indices.size());
  batch.indexCount = 0;
  this->batches.push_back(batch);
}

void Renderer2D::pushQuad(rhi::TextureHandle texture,
                          rhi::SamplerHandle sampler, float x, float y,
                          float width, float height, float uStart, float vStart,
                          float uEnd, float vEnd, const Color &color,
                          int depth) {
  this->ensureCapacity(4, 6);
  this->pushBatch(texture, sampler, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());

  this->vertices.push_back(
      {x, y, uStart, vStart, color.r, color.g, color.b, color.a});
  this->vertices.push_back(
      {x + width, y, uEnd, vStart, color.r, color.g, color.b, color.a});
  this->vertices.push_back(
      {x + width, y + height, uEnd, vEnd, color.r, color.g, color.b, color.a});
  this->vertices.push_back(
      {x, y + height, uStart, vEnd, color.r, color.g, color.b, color.a});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}

void Renderer2D::flush() {
  if (this->vertices.empty() || this->commandList == nullptr)
    return;

  rhi::CommandList &commandList = *this->commandList;
  commandList.updateBuffer(this->vertexBuffer, 0, this->vertices.data(),
                           this->vertices.size() * sizeof(GpuVertex2D));
  commandList.updateBuffer(this->indexBuffer, 0, this->indices.data(),
                           this->indices.size() * sizeof(uint32_t));

  for (size_t i = 0; i < this->batches.size(); ++i) {
    const uint32_t end = (i + 1 < this->batches.size())
                             ? this->batches[i + 1].indexOffset
                             : static_cast<uint32_t>(this->indices.size());
    this->batches[i].indexCount = end - this->batches[i].indexOffset;
  }

  std::stable_sort(
      this->batches.begin(), this->batches.end(),
      [](const Batch2D &a, const Batch2D &b) { return a.depth > b.depth; });

  commandList.bindPipeline(this->blendMode == BlendMode::Additive
                               ? this->additivePipeline
                               : this->alphaPipeline);
  const float resolution[4] = {static_cast<float>(this->screenWidth),
                               static_cast<float>(this->screenHeight), 0.0f,
                               0.0f};
  commandList.setPushConstants(resolution, sizeof(resolution));
  commandList.bindVertexBuffer(this->vertexBuffer);
  commandList.bindIndexBuffer(this->indexBuffer);

  for (const Batch2D &batch : this->batches) {
    if (batch.clip.enabled)
      commandList.enableScissor(batch.clip.x, batch.clip.y, batch.clip.width,
                                batch.clip.height);
    else
      commandList.disableScissor();

    commandList.bindTexture(0, batch.texture);
    commandList.bindSampler(0, batch.sampler);
    commandList.drawIndexed(batch.indexCount, batch.indexOffset);
  }

  commandList.disableScissor();

  this->vertices.clear();
  this->indices.clear();
  this->batches.clear();
}

void Renderer2D::enableScissor(int x, int y, int width, int height) {
  this->currentClip = ClipState{true, x, y, width, height};
}

void Renderer2D::disableScissor() { this->currentClip = ClipState{}; }

void Renderer2D::draw(rhi::TextureHandle texture, rhi::SamplerHandle sampler,
                      float x, float y, float width, float height,
                      const Color &color, int depth) {
  this->pushQuad(texture, sampler, x, y, width, height, 0.0f, 0.0f, 1.0f, 1.0f,
                 color, depth);
}

void Renderer2D::drawRect(float x, float y, float width, float height,
                          const Color &color, int depth) {
  this->pushQuad(this->whiteTexture, this->whiteSampler, x, y, width, height,
                 0.0f, 0.0f, 1.0f, 1.0f, color, depth);
}

void Renderer2D::drawTriangles(std::span<const Vertex2D> vertices, int depth) {
  if (vertices.empty() || vertices.size() % 3 != 0)
    return;

  this->ensureCapacity(vertices.size(), vertices.size());
  this->pushBatch(this->whiteTexture, this->whiteSampler, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());

  for (const Vertex2D &vertex : vertices) {
    this->vertices.push_back(
        {vertex.position.getX(), vertex.position.getY(), 0.0f, 0.0f,
         vertex.color.r, vertex.color.g, vertex.color.b, vertex.color.a});
  }

  for (std::size_t i = 0; i < vertices.size(); ++i)
    this->indices.push_back(base + static_cast<uint32_t>(i));
}

void Renderer2D::drawFrame(const RenderTarget &target, float x, float y,
                           float width, float height, int depth) {
  this->pushQuad(target.getColorTextureHandle(), target.getSampler(), x, y,
                 width, height, 0.0f, 1.0f, 1.0f, 0.0f, Color::WHITE, depth);
}

void Renderer2D::drawRegion(rhi::TextureHandle texture,
                            rhi::SamplerHandle sampler, float x, float y,
                            float width, float height, float uStart,
                            float vStart, float uEnd, float vEnd,
                            const Color &color, int depth) {
  this->pushQuad(texture, sampler, x, y, width, height, uStart, vStart, uEnd,
                 vEnd, color, depth);
}

void Renderer2D::drawRegionRotated(rhi::TextureHandle texture,
                                   rhi::SamplerHandle sampler, float centerX,
                                   float centerY, float width, float height,
                                   float angle, float uStart, float vStart,
                                   float uEnd, float vEnd, const Color &color,
                                   int depth) {
  this->ensureCapacity(4, 6);
  this->pushBatch(texture, sampler, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());
  const float halfWidth = width * 0.5f;
  const float halfHeight = height * 0.5f;
  const float cosine = std::cos(angle);
  const float sine = std::sin(angle);
  const float xs[4] = {-halfWidth, halfWidth, halfWidth, -halfWidth};
  const float ys[4] = {-halfHeight, -halfHeight, halfHeight, halfHeight};
  const float us[4] = {uStart, uEnd, uEnd, uStart};
  const float vs[4] = {vStart, vStart, vEnd, vEnd};

  for (int i = 0; i < 4; i++) {
    const float x = centerX + xs[i] * cosine - ys[i] * sine;
    const float y = centerY + xs[i] * sine + ys[i] * cosine;
    this->vertices.push_back(
        {x, y, us[i], vs[i], color.r, color.g, color.b, color.a});
  }

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}

void Renderer2D::drawLine(float x1, float y1, float x2, float y2, float width,
                          const Color &color, int depth) {
  const float dx = x2 - x1;
  const float dy = y2 - y1;
  const float length = std::sqrt(dx * dx + dy * dy);
  if (length <= 0.0f || width <= 0.0f)
    return;

  const float normalX = -dy / length * width * 0.5f;
  const float normalY = dx / length * width * 0.5f;

  this->ensureCapacity(4, 6);
  this->pushBatch(this->whiteTexture, this->whiteSampler, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());

  this->vertices.push_back({x1 + normalX, y1 + normalY, 0.0f, 0.0f, color.r,
                            color.g, color.b, color.a});
  this->vertices.push_back({x2 + normalX, y2 + normalY, 0.0f, 0.0f, color.r,
                            color.g, color.b, color.a});
  this->vertices.push_back({x2 - normalX, y2 - normalY, 0.0f, 0.0f, color.r,
                            color.g, color.b, color.a});
  this->vertices.push_back({x1 - normalX, y1 - normalY, 0.0f, 0.0f, color.r,
                            color.g, color.b, color.a});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}

} // namespace celeste::render
