#pragma once

#include "../window/window.h"
#include "shader.h"
#include "texture.h"

#include <cstdint>
#include <vector>

struct Vertex {
  float x, y;
  float u, v;
  float r, g, b, a;
};

struct Batch {
  unsigned int texture = 0;
  uint32_t indexOffset = 0;
  uint32_t indexCount = 0;
};

class Renderer {
private:
  unsigned int vao = 0;
  unsigned int vbo = 0;
  unsigned int ebo = 0;

  unsigned int whiteTexture = 0;

  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;
  std::vector<Batch> batches;

  Shader shader;

  void pushBatch(unsigned int texture);

public:
  bool create(const std::string &vertexPath, const std::string &fragmentPath);

  void destroy();

  void begin(int screenWidth, int screenHeight);

  void flush();

  void drawRect(float x, float y, float w, float h, float r, float g, float b,
                float a);

  void drawSprite(const Texture &texture, float x, float y);

  void drawFrame(const WindowFrame &frame, float x, float y, float width,
                 float height);
};
