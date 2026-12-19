#include "engine/render/renderer2d.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <glad/gl.h>

bool Renderer2D::create(const std::string &vertexPath,
                        const std::string &fragmentPath) {
  if (!this->shader.load(vertexPath, fragmentPath))
    return false;

  glGenVertexArrays(1, &this->vao);
  glBindVertexArray(this->vao);

  glGenBuffers(1, &this->vbo);
  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);

  glGenBuffers(1, &this->ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->ebo);

  const int stride = sizeof(Vertex2D);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(0));
  glEnableVertexAttribArray(0);

  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(2 * sizeof(float)));
  glEnableVertexAttribArray(1);

  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(4 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glBindVertexArray(0);

  const uint32_t white = 0xFFFFFFFF;
  glGenTextures(1, &this->whiteTexture);
  glBindTexture(GL_TEXTURE_2D, this->whiteTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               &white);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  return true;
}

void Renderer2D::destroy() {
  if (this->whiteTexture != 0) {
    glDeleteTextures(1, &this->whiteTexture);
    this->whiteTexture = 0;
  }

  if (this->ebo != 0) {
    glDeleteBuffers(1, &this->ebo);
    this->ebo = 0;
  }

  if (this->vbo != 0) {
    glDeleteBuffers(1, &this->vbo);
    this->vbo = 0;
  }

  if (this->vao != 0) {
    glDeleteVertexArrays(1, &this->vao);
    this->vao = 0;
  }

  this->shader.destroy();
}

void Renderer2D::applyState() {
  glViewport(0, 0, this->screenWidth, this->screenHeight);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  this->shader.use();
  this->shader.setInt("uTexture", 0);
  this->shader.setVec2("uResolution", static_cast<float>(this->screenWidth),
                       static_cast<float>(this->screenHeight));

  glBindVertexArray(this->vao);
}

void Renderer2D::begin(int screenWidth, int screenHeight) {
  this->screenWidth = screenWidth;
  this->screenHeight = screenHeight;

  this->applyState();
}

void Renderer2D::pushBatch(unsigned int texture, int depth) {
  if (!this->batches.empty() && this->batches.back().texture == texture &&
      this->batches.back().depth == depth)
    return;

  Batch2D batch;
  batch.texture = texture;
  batch.depth = depth;
  batch.indexOffset = static_cast<uint32_t>(this->indices.size());
  batch.indexCount = 0;
  this->batches.push_back(batch);
}

void Renderer2D::pushQuad(unsigned int texture, float x, float y, float width,
                          float height, float uStart, float vStart, float uEnd,
                          float vEnd, const Color &color, int depth) {
  this->pushBatch(texture, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());

  this->vertices.push_back(
      {x, y, uStart, vStart, color.r, color.g, color.b, color.a});
  this->vertices.push_back(
      {x + width, y, uEnd, vStart, color.r, color.g, color.b, color.a});
  this->vertices.push_back({x + width, y + height, uEnd, vEnd, color.r,
                            color.g, color.b, color.a});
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
  if (this->vertices.empty())
    return;

  this->applyState();

  for (size_t i = 0; i < this->batches.size(); ++i) {
    const uint32_t end = (i + 1 < this->batches.size())
                             ? this->batches[i + 1].indexOffset
                             : static_cast<uint32_t>(this->indices.size());
    this->batches[i].indexCount = end - this->batches[i].indexOffset;
  }

  std::stable_sort(
      this->batches.begin(), this->batches.end(),
      [](const Batch2D &a, const Batch2D &b) { return a.depth > b.depth; });

  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);
  glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex2D),
               this->vertices.data(), GL_STREAM_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(uint32_t),
               this->indices.data(), GL_STREAM_DRAW);

  for (auto &batch : this->batches) {
    const unsigned int tex =
        batch.texture != 0 ? batch.texture : this->whiteTexture;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);

    glDrawElements(
        GL_TRIANGLES, batch.indexCount, GL_UNSIGNED_INT,
        reinterpret_cast<const void *>(batch.indexOffset * sizeof(uint32_t)));
  }

  this->vertices.clear();
  this->indices.clear();
  this->batches.clear();
}

void Renderer2D::draw(unsigned int texture, float x, float y, float width,
                      float height, const Color &color, int depth) {
  this->pushQuad(texture, x, y, width, height, 0.0f, 0.0f, 1.0f, 1.0f, color,
                 depth);
}

void Renderer2D::drawRect(float x, float y, float width, float height,
                          const Color &color, int depth) {
  this->draw(0, x, y, width, height, color, depth);
}

void Renderer2D::drawFrame(const RenderTarget &target, float x, float y,
                           float width, float height, int depth) {
  this->pushQuad(target.getColorTexture(), x, y, width, height, 0.0f, 1.0f,
                 1.0f, 0.0f, Color::WHITE, depth);
}

void Renderer2D::drawRegion(unsigned int texture, float x, float y, float width,
                            float height, float uStart, float vStart,
                            float uEnd, float vEnd, const Color &color,
                            int depth) {
  this->pushQuad(texture, x, y, width, height, uStart, vStart, uEnd, vEnd,
                 color, depth);
}

void Renderer2D::drawRegionRotated(unsigned int texture, float centerX,
                                   float centerY, float width, float height,
                                   float angle, float uStart, float vStart,
                                   float uEnd, float vEnd, const Color &color,
                                   int depth) {
  this->pushBatch(texture, depth);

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
    this->vertices.push_back({x, y, us[i], vs[i], color.r, color.g, color.b,
                              color.a});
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

  this->pushBatch(0, depth);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());

  this->vertices.push_back({x1 + normalX, y1 + normalY, 0.0f, 0.0f,
                            color.r, color.g, color.b, color.a});
  this->vertices.push_back({x2 + normalX, y2 + normalY, 0.0f, 0.0f,
                            color.r, color.g, color.b, color.a});
  this->vertices.push_back({x2 - normalX, y2 - normalY, 0.0f, 0.0f,
                            color.r, color.g, color.b, color.a});
  this->vertices.push_back({x1 - normalX, y1 - normalY, 0.0f, 0.0f,
                            color.r, color.g, color.b, color.a});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}
