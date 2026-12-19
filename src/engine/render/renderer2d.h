#pragma once

#include "engine/render/color.h"
#include "engine/render/render_target.h"
#include "engine/render/shader.h"

#include <cstdint>
#include <string>
#include <vector>

struct Vertex2D {
  float x, y;
  float u, v;
  float r, g, b, a;
};

struct Batch2D {
  unsigned int texture = 0;
  uint32_t indexOffset = 0;
  uint32_t indexCount = 0;
  int depth = 0;
};

class Renderer2D {
private:
  unsigned int vao = 0;
  unsigned int vbo = 0;
  unsigned int ebo = 0;

  unsigned int whiteTexture = 0;

  std::vector<Vertex2D> vertices;
  std::vector<uint32_t> indices;
  std::vector<Batch2D> batches;

  Shader shader;

  int screenWidth = 0;
  int screenHeight = 0;

  void applyState();

  void pushBatch(unsigned int texture, int depth);

  void pushQuad(unsigned int texture, float x, float y, float width,
                float height, float uStart, float vStart, float uEnd,
                float vEnd, const Color &color, int depth);

public:
  bool create(const std::string &vertexPath, const std::string &fragmentPath);

  void destroy();

  void begin(int screenWidth, int screenHeight);

  void flush();

  void draw(unsigned int texture, float x, float y, float width, float height,
            const Color &color = Color::WHITE, int depth = 0);

  void drawRect(float x, float y, float width, float height,
                const Color &color = Color::WHITE, int depth = 0);

  void drawFrame(const RenderTarget &target, float x, float y, float width,
                 float height, int depth = 0);

  void drawRegion(unsigned int texture, float x, float y, float width,
                  float height, float uStart, float vStart, float uEnd,
                  float vEnd, const Color &color = Color::WHITE,
                  int depth = 0);

  void drawRegionRotated(unsigned int texture, float centerX, float centerY,
                         float width, float height, float angle,
                         float uStart, float vStart, float uEnd, float vEnd,
                         const Color &color = Color::WHITE, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                const Color &color = Color::WHITE, int depth = 0);
};
