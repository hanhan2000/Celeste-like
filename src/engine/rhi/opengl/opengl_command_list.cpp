#include "engine/rhi/opengl/opengl_command_list.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace celeste::rhi::opengl {

namespace {

GLenum toGLTopology(PrimitiveTopology topology) {
  switch (topology) {
  case PrimitiveTopology::Triangles:
    return GL_TRIANGLES;
  case PrimitiveTopology::TriangleStrip:
    return GL_TRIANGLE_STRIP;
  }
  return GL_TRIANGLES;
}

GLint componentCount(VertexFormat format) {
  switch (format) {
  case VertexFormat::Float2:
    return 2;
  case VertexFormat::Float3:
    return 3;
  case VertexFormat::Float4:
    return 4;
  }
  return 0;
}

} // namespace

OpenGLCommandList::OpenGLCommandList(OpenGLDevice &device) : device(device) {}

void OpenGLCommandList::applyPipelineState(const OpenGLPipeline &pipeline) {
  if (pipeline.depthTest) {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
  } else {
    glDisable(GL_DEPTH_TEST);
  }
  glDepthMask(pipeline.depthWrite ? GL_TRUE : GL_FALSE);

  if (pipeline.cull == CullMode::None) {
    glDisable(GL_CULL_FACE);
  } else {
    glEnable(GL_CULL_FACE);
    glCullFace(pipeline.cull == CullMode::Back ? GL_BACK : GL_FRONT);
    glFrontFace(GL_CCW);
  }

  if (pipeline.blend == BlendMode::None) {
    glDisable(GL_BLEND);
  } else {
    glEnable(GL_BLEND);
    if (pipeline.blend == BlendMode::Alpha) {
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                          GL_ONE_MINUS_SRC_ALPHA);
    } else if (pipeline.blend == BlendMode::PremultipliedAlpha) {
      glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                          GL_ONE_MINUS_SRC_ALPHA);
    } else {
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
    }
  }
}

void OpenGLCommandList::applyVertexLayout(const OpenGLPipeline &pipeline) {
  OpenGLBuffer *buffer = this->device.findBuffer(this->vertexBuffer);
  if (buffer == nullptr)
    return;

  glBindBuffer(GL_ARRAY_BUFFER, buffer->id);
  for (const VertexAttribute &attribute : pipeline.vertexLayout.attributes) {
    glVertexAttribPointer(attribute.location, componentCount(attribute.format),
                          GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(pipeline.vertexLayout.stride),
                          reinterpret_cast<const void *>(
                              static_cast<uintptr_t>(attribute.offset)));
  }
}

void OpenGLCommandList::begin() {
  this->pipeline = {};
  this->vertexBuffer = {};
  this->indexBuffer = {};
  this->renderTarget = {};
  glDisable(GL_SCISSOR_TEST);
}

void OpenGLCommandList::end() {
  glDisable(GL_SCISSOR_TEST);
  glBindVertexArray(0);
  glUseProgram(0);
}

void OpenGLCommandList::beginRenderTarget(RenderTargetHandle target,
                                          const ClearDesc &clear) {
  OpenGLRenderTarget *renderTarget = this->device.findRenderTarget(target);
  if (renderTarget == nullptr)
    return;

  glBindFramebuffer(GL_FRAMEBUFFER, renderTarget->fbo);
  glViewport(0, 0, renderTarget->width, renderTarget->height);
  glDisable(GL_SCISSOR_TEST);

  GLbitfield clearBits = 0;
  if (clear.color && renderTarget->hasColor) {
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(clear.r, clear.g, clear.b, clear.a);
    clearBits |= GL_COLOR_BUFFER_BIT;
  }
  if (clear.depth && renderTarget->hasDepth) {
    glDepthMask(GL_TRUE);
    glClearDepth(clear.depthValue);
    clearBits |= GL_DEPTH_BUFFER_BIT;
  }
  if (clearBits != 0)
    glClear(clearBits);

  this->renderTarget = target;
}

void OpenGLCommandList::transitionRenderTarget(RenderTargetHandle,
                                               ResourceState,
                                               ResourceState) {
  // OpenGL 由驱动隐式同步；RDG 的状态转换在其它后端映射为 barrier。
}

void OpenGLCommandList::endRenderTarget() {
  glDisable(GL_SCISSOR_TEST);
  this->renderTarget = {};
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void OpenGLCommandList::setViewport(int x, int y, int width, int height) {
  glViewport(x, y, width, height);
}

void OpenGLCommandList::enableScissor(int x, int y, int width, int height) {
  OpenGLRenderTarget *target =
      this->device.findRenderTarget(this->renderTarget);
  if (target == nullptr)
    return;

  const int left = std::clamp(x, 0, target->width);
  const int top = std::clamp(y, 0, target->height);
  const int right = std::clamp(x + width, 0, target->width);
  const int bottom = std::clamp(y + height, 0, target->height);

  glEnable(GL_SCISSOR_TEST);
  glScissor(left, target->height - bottom, std::max(0, right - left),
            std::max(0, bottom - top));
}

void OpenGLCommandList::disableScissor() { glDisable(GL_SCISSOR_TEST); }

void OpenGLCommandList::bindPipeline(PipelineHandle handle) {
  OpenGLPipeline *pipeline = this->device.findPipeline(handle);
  if (pipeline == nullptr)
    return;

  this->pipeline = handle;
  glUseProgram(pipeline->program);
  this->applyPipelineState(*pipeline);
  glBindVertexArray(pipeline->vao);

  if (this->vertexBuffer)
    this->applyVertexLayout(*pipeline);

  if (this->indexBuffer) {
    OpenGLBuffer *index = this->device.findBuffer(this->indexBuffer);
    if (index != nullptr)
      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index->id);
  }
}

void OpenGLCommandList::bindVertexBuffer(BufferHandle handle) {
  if (this->device.findBuffer(handle) == nullptr)
    return;

  this->vertexBuffer = handle;
  OpenGLPipeline *pipeline = this->device.findPipeline(this->pipeline);
  if (pipeline != nullptr)
    this->applyVertexLayout(*pipeline);
}

void OpenGLCommandList::bindIndexBuffer(BufferHandle handle,
                                        IndexFormat format) {
  if (format != IndexFormat::UInt32) {
    std::fprintf(stderr, "RHI: 目前只支持 uint32 索引\n");
    return;
  }

  OpenGLBuffer *buffer = this->device.findBuffer(handle);
  if (buffer == nullptr)
    return;

  this->indexBuffer = handle;
  OpenGLPipeline *pipeline = this->device.findPipeline(this->pipeline);
  if (pipeline == nullptr)
    return;

  glBindVertexArray(pipeline->vao);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer->id);
}

void OpenGLCommandList::bindUniformBuffer(uint32_t slot, BufferHandle handle) {
  if (slot == 0) {
    std::fprintf(stderr, "RHI: uniform buffer 槽 0 预留给 PushConstants\n");
    return;
  }

  OpenGLBuffer *buffer = this->device.findBuffer(handle);
  if (buffer == nullptr)
    return;
  glBindBufferBase(GL_UNIFORM_BUFFER, slot, buffer->id);
}

void OpenGLCommandList::bindTexture(uint32_t slot, TextureHandle handle) {
  glActiveTexture(GL_TEXTURE0 + slot);
  OpenGLTexture *texture = this->device.findTexture(handle);
  glBindTexture(GL_TEXTURE_2D, texture != nullptr ? texture->id : 0);
}

void OpenGLCommandList::bindSampler(uint32_t slot, SamplerHandle handle) {
  OpenGLSampler *sampler = this->device.findSampler(handle);
  glBindSampler(slot, sampler != nullptr ? sampler->id : 0);
}

void OpenGLCommandList::setPushConstants(const void *data, uint32_t size) {
  if (data == nullptr || size == 0)
    return;

  if (size > PUSH_CONSTANT_MAX_SIZE) {
    std::fprintf(stderr, "RHI: push constant 超过 %u 字节\n",
                 PUSH_CONSTANT_MAX_SIZE);
    return;
  }

  const GLuint buffer = this->device.getPushConstantBuffer();
  glBindBuffer(GL_UNIFORM_BUFFER, buffer);
  glBufferSubData(GL_UNIFORM_BUFFER, 0, static_cast<GLsizeiptr>(size), data);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, buffer);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void OpenGLCommandList::draw(uint32_t vertexCount, uint32_t firstVertex) {
  OpenGLPipeline *pipeline = this->device.findPipeline(this->pipeline);
  OpenGLBuffer *vertex = this->device.findBuffer(this->vertexBuffer);
  if (pipeline == nullptr || vertex == nullptr)
    return;

  glBindVertexArray(pipeline->vao);
  glDrawArrays(toGLTopology(pipeline->topology),
               static_cast<GLint>(firstVertex),
               static_cast<GLsizei>(vertexCount));
}

void OpenGLCommandList::drawIndexed(uint32_t indexCount, uint32_t firstIndex) {
  OpenGLPipeline *pipeline = this->device.findPipeline(this->pipeline);
  OpenGLBuffer *vertex = this->device.findBuffer(this->vertexBuffer);
  OpenGLBuffer *index = this->device.findBuffer(this->indexBuffer);
  if (pipeline == nullptr || vertex == nullptr || index == nullptr)
    return;

  glBindVertexArray(pipeline->vao);
  glDrawElements(toGLTopology(pipeline->topology),
                 static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT,
                 reinterpret_cast<const void *>(
                     static_cast<uintptr_t>(firstIndex) * sizeof(uint32_t)));
}

void OpenGLCommandList::updateBuffer(BufferHandle handle, uint64_t offset,
                                     const void *data, uint64_t size) {
  OpenGLBuffer *buffer = this->device.findBuffer(handle);
  if (buffer == nullptr || data == nullptr || size == 0)
    return;

  if (offset + size > buffer->size) {
    std::fprintf(stderr, "RHI: buffer 更新越界\n");
    return;
  }

  GLint previousVao = 0;
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
  glBindVertexArray(this->device.getScratchVao());
  glBindBuffer(buffer->target, buffer->id);
  glBufferSubData(buffer->target, static_cast<GLintptr>(offset),
                  static_cast<GLsizeiptr>(size), data);
  glBindBuffer(buffer->target, 0);
  glBindVertexArray(static_cast<GLuint>(previousVao));
}

} // namespace celeste::rhi::opengl
