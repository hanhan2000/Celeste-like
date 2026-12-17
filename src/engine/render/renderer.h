#pragma once

#include "engine/render/render_target.h"
#include "engine/window/window.h"
#include "shader.h"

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
  int depth = 0;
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

  void pushBatch(unsigned int texture, int depth);

  void pushQuad(unsigned int texture, float x, float y, float width,
                float height, float uStart, float vStart, float uEnd,
                float vEnd, float r, float g, float b, float a, int depth);

public:
  bool create(const std::string &vertexPath, const std::string &fragmentPath);

  void destroy();

  void begin(int screenWidth, int screenHeight);

  void flush();

  void draw(unsigned int texture, float x, float y, float width, float height,
            float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f,
            int depth = 0);

  void drawRect(float x, float y, float width, float height, float r, float g,
                float b, float a, int depth = 0);

  // void drawSprite(const Texture &texture, float x, float y);

  void drawFrame(const RenderTarget &target, float x, float y, float width,
                 float height, int depth = 0);

  void drawRegion(unsigned int texture, float x, float y, float width,
                  float height, float uStart, float vStart, float uEnd,
                  float vEnd, float r = 1.0f, float g = 1.0f, float b = 1.0f,
                  float a = 1.0, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f,
                int depth = 0);
};
