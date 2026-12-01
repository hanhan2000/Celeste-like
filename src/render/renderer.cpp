#include "renderer.h"

#include <cstddef>
#include <cstdint>
#include <glad/gl.h>

bool Renderer::create(const std::string &vertexPath,
                      const std::string &fragmentPath) {
  if (!this->shader.load(vertexPath, fragmentPath))
    return false;

  glGenVertexArrays(1, &this->vao);
  glBindVertexArray(this->vao);

  glGenBuffers(1, &this->vbo);
  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);

  glGenBuffers(1, &this->ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->ebo);

  const int stride = sizeof(Vertex);

  // 位置
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(0));
  glEnableVertexAttribArray(0);

  // 纹理
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(2 * sizeof(float)));
  glEnableVertexAttribArray(1);

  // 顶点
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

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  return true;
}

void Renderer::destroy() {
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

void Renderer::begin(int screenWidth, int screenHeight) {
  glViewport(0, 0, screenWidth, screenHeight);
  glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  this->shader.use();
  this->shader.setInt("uTexture", 0);
  this->shader.setVec2("uResolution", static_cast<float>(screenWidth),
                       static_cast<float>(screenHeight));

  glBindVertexArray(this->vao);
}

void Renderer::pushBatch(unsigned int texture) {
  if (!this->batches.empty() && this->batches.back().texture == texture)
    return;

  Batch batch;
  batch.texture = texture;
  batch.indexOffset = static_cast<uint32_t>(this->indices.size());
  batch.indexCount = 0;
  this->batches.push_back(batch);
}

void Renderer::flush() {
  if (this->vertices.empty())
    return;

  for (size_t i = 0; i < this->batches.size(); ++i) {
    const uint32_t end = (i + 1 < this->batches.size())
                             ? this->batches[i + 1].indexOffset
                             : static_cast<uint32_t>(this->indices.size());
    this->batches[i].indexCount = end - this->batches[i].indexOffset;
  }

  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);
  glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex),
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

void Renderer::drawRect(float x, float y, float w, float h, float r, float g,
                        float b, float a) {
  this->pushBatch(0);

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());
  this->vertices.push_back({x, y, 0.0f, 0.0f, r, g, b, a});
  this->vertices.push_back({x + w, y, 0.0f, 0.0f, r, g, b, a});
  this->vertices.push_back({x + w, y + h, 0.0f, 0.0f, r, g, b, a});
  this->vertices.push_back({x, y + h, 0.0f, 0.0f, r, g, b, a});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}

void Renderer::drawSprite(const Texture &texture, float x, float y) {
  this->pushBatch(texture.getId());

  const float width = static_cast<float>(texture.getWidth());
  const float height = static_cast<float>(texture.getHeight());

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());
  this->vertices.push_back({x, y, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back({x + width, y, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back(
      {x + width, y + height, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back({x, y + height, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}

void Renderer::drawFrame(const WindowFrame &frame, float x, float y,
                         float width, float height) {
  this->pushBatch(frame.getColorTexture());

  const uint32_t base = static_cast<uint32_t>(this->vertices.size());
  this->vertices.push_back({x, y, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back({x + width, y, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back(
      {x + width, y + height, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});
  this->vertices.push_back({x, y + height, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f});

  this->indices.push_back(base + 0);
  this->indices.push_back(base + 1);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 0);
  this->indices.push_back(base + 2);
  this->indices.push_back(base + 3);
}
