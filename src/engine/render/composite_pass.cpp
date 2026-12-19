#include "engine/render/composite_pass.h"

#include "engine/render/render_target.h"

#include <glad/gl.h>

CompositePass::~CompositePass() { this->destroy(); }

bool CompositePass::create(const std::string &assetRoot) {
  if (!this->shader.load(assetRoot + "/shaders/composite.vert",
                         assetRoot + "/shaders/composite.frag"))
    return false;

  const float vertices[] = {
      -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
  };

  glGenVertexArrays(1, &this->vao);
  glBindVertexArray(this->vao);

  glGenBuffers(1, &this->vbo);
  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
  glEnableVertexAttribArray(0);

  glBindVertexArray(0);
  return true;
}

void CompositePass::destroy() {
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

void CompositePass::execute(RenderContext &context) {
  if (context.finalTarget == nullptr || context.target3D == nullptr ||
      context.target2D == nullptr)
    return;

  context.finalTarget->bind();

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);

  this->shader.use();
  this->shader.setInt("uScene3D", 0);
  this->shader.setInt("uCanvas2D", 1);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, context.target3D->getColorTexture());

  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, context.target2D->getColorTexture());

  glBindVertexArray(this->vao);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glBindVertexArray(0);
  glActiveTexture(GL_TEXTURE0);
}
