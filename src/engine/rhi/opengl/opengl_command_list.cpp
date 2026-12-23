#include "engine/rhi/opengl/opengl_command_list.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <type_traits>
#include <unordered_map>
#include <utility>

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

OpenGLCommandList::OpenGLCommandList(OpenGLDevice &device) : device(device) {
  glGenBuffers(1, &this->pushConstantBuffer);
  glBindBuffer(GL_UNIFORM_BUFFER, this->pushConstantBuffer);
  glBufferData(GL_UNIFORM_BUFFER,
               static_cast<GLsizeiptr>(device.getCaps().maxPushConstantSize),
               nullptr, GL_DYNAMIC_DRAW);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

OpenGLCommandList::~OpenGLCommandList() {
  if (this->pushConstantBuffer != 0)
    glDeleteBuffers(1, &this->pushConstantBuffer);
}

void OpenGLCommandList::begin() {
  this->commands.clear();
  this->recording = true;
}

void OpenGLCommandList::end() { this->recording = false; }

void OpenGLCommandList::beginRenderPass(const RenderPassDesc &desc) {
  if (!this->recording)
    return;
  this->commands.push_back(BeginRenderPassCommand{desc});
}

void OpenGLCommandList::endRenderPass() {
  if (!this->recording)
    return;
  this->commands.push_back(EndRenderPassCommand{});
}

void OpenGLCommandList::setViewport(int x, int y, int width, int height) {
  if (!this->recording)
    return;
  this->commands.push_back(
      SetViewportCommand{x, y, width, height});
}

void OpenGLCommandList::enableScissor(int x, int y, int width, int height) {
  if (!this->recording)
    return;
  this->commands.push_back(ScissorCommand{true, x, y, width, height});
}

void OpenGLCommandList::disableScissor() {
  if (!this->recording)
    return;
  this->commands.push_back(ScissorCommand{false, 0, 0, 0, 0});
}

void OpenGLCommandList::bindPipeline(PipelineHandle pipeline) {
  if (!this->recording)
    return;
  this->commands.push_back(BindPipelineCommand{pipeline});
}

void OpenGLCommandList::bindVertexBuffer(std::uint32_t binding,
                                         BufferHandle buffer,
                                         std::uint64_t offset) {
  if (!this->recording)
    return;
  this->commands.push_back(
      BindVertexBufferCommand{binding, buffer, offset});
}

void OpenGLCommandList::bindIndexBuffer(BufferHandle buffer,
                                        std::uint64_t offset,
                                        IndexFormat format) {
  if (!this->recording)
    return;
  this->commands.push_back(BindIndexBufferCommand{buffer, offset, format});
}

void OpenGLCommandList::bindDescriptorSet(
    std::uint32_t set, DescriptorSetHandle descriptorSet,
    std::span<const std::uint32_t> dynamicOffsets) {
  if (!this->recording)
    return;
  BindDescriptorSetCommand command;
  command.set = set;
  command.descriptorSet = descriptorSet;
  command.dynamicOffsets.assign(dynamicOffsets.begin(), dynamicOffsets.end());
  this->commands.push_back(std::move(command));
}

void OpenGLCommandList::pushConstants(ShaderStageMask stages,
                                      std::uint32_t offset, const void *data,
                                      std::uint32_t size) {
  if (!this->recording || data == nullptr || size == 0)
    return;

  if (offset + size > this->device.getCaps().maxPushConstantSize) {
    std::fprintf(stderr, "RHI: push constant 越界\n");
    return;
  }

  PushConstantsCommand command;
  command.stages = stages;
  command.offset = offset;
  const auto *bytes = static_cast<const std::uint8_t *>(data);
  command.data.assign(bytes, bytes + size);
  this->commands.push_back(std::move(command));
}

void OpenGLCommandList::draw(std::uint32_t vertexCount,
                             std::uint32_t firstVertex) {
  if (!this->recording)
    return;
  this->commands.push_back(DrawCommand{vertexCount, firstVertex});
}

void OpenGLCommandList::drawIndexed(std::uint32_t indexCount,
                                    std::uint32_t firstIndex) {
  if (!this->recording)
    return;
  this->commands.push_back(DrawIndexedCommand{indexCount, firstIndex});
}

void OpenGLCommandList::updateBuffer(BufferHandle buffer, std::uint64_t offset,
                                     const void *data, std::uint64_t size) {
  if (!this->recording || data == nullptr || size == 0)
    return;

  UpdateBufferCommand command;
  command.buffer = buffer;
  command.offset = offset;
  const auto *bytes = static_cast<const std::uint8_t *>(data);
  command.data.assign(bytes, bytes + size);
  this->commands.push_back(std::move(command));
}

void OpenGLCommandList::transitionTexture(TextureHandle, ResourceState,
                                          ResourceState) {}

void OpenGLCommandList::replay() {
  if (this->commands.empty())
    return;

  struct BoundSet {
    DescriptorSetHandle handle;
    std::vector<std::uint32_t> dynamicOffsets;
  };
  struct BoundVertexBuffer {
    BufferHandle handle;
    std::uint64_t offset = 0;
  };
  struct BoundIndexBuffer {
    BufferHandle handle;
    std::uint64_t offset = 0;
    bool valid = false;
  };

  OpenGLPipeline *currentPipeline = nullptr;
  OpenGLRenderTarget *currentTarget = nullptr;
  std::unordered_map<std::uint32_t, BoundSet> boundSets;
  std::unordered_map<std::uint32_t, BoundVertexBuffer> vertexBuffers;
  BoundIndexBuffer indexBuffer;

  const std::uint32_t maxPush = this->device.getCaps().maxPushConstantSize;
  std::vector<std::uint8_t> pushData(maxPush, 0);
  bool pushDirty = false;

  glDisable(GL_SCISSOR_TEST);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindVertexArray(0);
  glUseProgram(0);

  const auto applyPipelineState = [](const OpenGLPipeline &pipeline) {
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
  };

  const auto applyVertexLayout = [&](const OpenGLPipeline &pipeline) -> bool {
    glBindVertexArray(pipeline.vao);
    for (const VertexInputBinding &binding : pipeline.vertexLayout.bindings) {
      const auto found = vertexBuffers.find(binding.binding);
      if (found == vertexBuffers.end())
        continue;

      OpenGLBuffer *buffer = this->device.findBuffer(found->second.handle);
      if (buffer == nullptr)
        continue;

      glBindBuffer(GL_ARRAY_BUFFER, buffer->id);
      for (const VertexAttribute &attribute : pipeline.vertexLayout.attributes) {
        if (attribute.binding != binding.binding)
          continue;

        const GLint components = componentCount(attribute.format);
        if (components == 0)
          continue;

        glVertexAttribPointer(
            attribute.location, components, GL_FLOAT, GL_FALSE,
            static_cast<GLsizei>(binding.stride),
            reinterpret_cast<const void *>(static_cast<std::uintptr_t>(
                found->second.offset + attribute.offset)));
        glVertexAttribDivisor(attribute.location,
                              binding.inputRate == VertexInputRate::PerInstance
                                  ? 1
                                  : 0);
      }
    }
    return true;
  };

  const auto bindDescriptorSets = [&](const OpenGLPipeline &pipeline) -> bool {
    for (const OpenGLPipelineBinding &binding : pipeline.bindings) {
      const auto setFound = boundSets.find(binding.set);
      if (setFound == boundSets.end()) {
        std::fprintf(stderr, "RHI: 缺少 descriptor set %u\n", binding.set);
        return false;
      }

      OpenGLDescriptorSet *set =
          this->device.findDescriptorSet(setFound->second.handle);
      if (set == nullptr) {
        std::fprintf(stderr, "RHI: descriptor set 无效\n");
        return false;
      }
      if (binding.set >= pipeline.setLayouts.size() ||
          set->layout != pipeline.setLayouts[binding.set]) {
        std::fprintf(stderr, "RHI: descriptor set layout 与 pipeline 不匹配\n");
        return false;
      }

      const auto entryFound = set->entries.find(binding.binding);
      if (entryFound == set->entries.end()) {
        std::fprintf(stderr, "RHI: descriptor set 缺少 binding %u\n",
                     binding.binding);
        return false;
      }

      if (binding.type == DescriptorType::UniformBuffer) {
        const BufferBinding *bufferBinding =
            std::get_if<BufferBinding>(&entryFound->second);
        if (bufferBinding == nullptr)
          return false;

        OpenGLBuffer *buffer = this->device.findBuffer(bufferBinding->buffer);
        if (buffer == nullptr)
          return false;

        std::uint64_t dynamicOffset = 0;
        if (binding.dynamicOffset) {
          if (binding.dynamicIndex >=
              setFound->second.dynamicOffsets.size())
            return false;
          dynamicOffset = setFound->second.dynamicOffsets[binding.dynamicIndex];
        }

        const std::uint64_t offset = bufferBinding->offset + dynamicOffset;
        if (offset > buffer->size)
          return false;

        std::uint64_t size = bufferBinding->size;
        if (size == 0)
          size = buffer->size - offset;
        if (size == 0 || offset + size > buffer->size)
          return false;

        glBindBufferRange(GL_UNIFORM_BUFFER, binding.glBinding, buffer->id,
                          static_cast<GLintptr>(offset),
                          static_cast<GLsizeiptr>(size));
        continue;
      }

      const TextureSamplerBinding *textureBinding =
          std::get_if<TextureSamplerBinding>(&entryFound->second);
      if (textureBinding == nullptr)
        return false;

      OpenGLTexture *texture = this->device.findTexture(textureBinding->texture);
      OpenGLSampler *sampler = this->device.findSampler(textureBinding->sampler);
      if (texture == nullptr || sampler == nullptr)
        return false;

      glActiveTexture(GL_TEXTURE0 + binding.glBinding);
      glBindTexture(GL_TEXTURE_2D, texture->id);
      glBindSampler(binding.glBinding, sampler->id);
    }
    return true;
  };

  const auto bindPushConstants = [&](const OpenGLPipeline &pipeline) {
    if (!pipeline.hasPushConstants)
      return;

    if (pushDirty) {
      glBindBuffer(GL_UNIFORM_BUFFER, this->pushConstantBuffer);
      glBufferSubData(GL_UNIFORM_BUFFER, 0,
                      static_cast<GLsizeiptr>(maxPush), pushData.data());
      pushDirty = false;
    }
    glBindBufferRange(GL_UNIFORM_BUFFER, pipeline.pushConstantGlBinding,
                      this->pushConstantBuffer, 0,
                      static_cast<GLsizeiptr>(maxPush));
  };

  const auto drawPrimitives = [&](std::uint32_t count, std::uint32_t first,
                                  bool indexed) {
    if (currentPipeline == nullptr)
      return;

    applyVertexLayout(*currentPipeline);

    if (indexed) {
      if (!indexBuffer.valid)
        return;
      OpenGLBuffer *buffer = this->device.findBuffer(indexBuffer.handle);
      if (buffer == nullptr)
        return;
      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer->id);
    }

    if (!bindDescriptorSets(*currentPipeline))
      return;

    bindPushConstants(*currentPipeline);

    if (!indexed) {
      glDrawArrays(toGLTopology(currentPipeline->topology),
                   static_cast<GLint>(first), static_cast<GLsizei>(count));
      return;
    }

    glDrawElements(
        toGLTopology(currentPipeline->topology), static_cast<GLsizei>(count),
        GL_UNSIGNED_INT,
        reinterpret_cast<const void *>(static_cast<std::uintptr_t>(
            indexBuffer.offset +
            static_cast<std::uint64_t>(first) * sizeof(std::uint32_t))));
  };

  for (const Command &command : this->commands) {
    std::visit(
        [&](const auto &cmd) {
          using T = std::decay_t<decltype(cmd)>;

          if constexpr (std::is_same_v<T, BeginRenderPassCommand>) {
            OpenGLRenderTarget *target =
                this->device.findRenderTarget(cmd.desc.target);
            if (target == nullptr)
              return;

            glBindFramebuffer(GL_FRAMEBUFFER, target->fbo);
            glViewport(0, 0, target->width, target->height);
            glDisable(GL_SCISSOR_TEST);

            if (target->hasColor && cmd.desc.colorLoad == LoadOp::Clear) {
              glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
              glClearColor(cmd.desc.colorClear.r, cmd.desc.colorClear.g,
                           cmd.desc.colorClear.b, cmd.desc.colorClear.a);
              glClear(GL_COLOR_BUFFER_BIT);
            }
            if (target->hasDepth && cmd.desc.depthLoad == LoadOp::Clear) {
              glDepthMask(GL_TRUE);
              glClearDepth(cmd.desc.depthClear);
              glClear(GL_DEPTH_BUFFER_BIT);
            }

            currentTarget = target;
            return;
          }

          if constexpr (std::is_same_v<T, EndRenderPassCommand>) {
            glDisable(GL_SCISSOR_TEST);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            currentTarget = nullptr;
            return;
          }

          if constexpr (std::is_same_v<T, SetViewportCommand>) {
            glViewport(cmd.x, cmd.y, cmd.width, cmd.height);
            return;
          }

          if constexpr (std::is_same_v<T, ScissorCommand>) {
            if (!cmd.enabled) {
              glDisable(GL_SCISSOR_TEST);
              return;
            }
            if (currentTarget == nullptr)
              return;
            const int left = std::clamp(cmd.x, 0, currentTarget->width);
            const int top = std::clamp(cmd.y, 0, currentTarget->height);
            const int right =
                std::clamp(cmd.x + cmd.width, 0, currentTarget->width);
            const int bottom =
                std::clamp(cmd.y + cmd.height, 0, currentTarget->height);
            glEnable(GL_SCISSOR_TEST);
            glScissor(left, currentTarget->height - bottom,
                      std::max(0, right - left),
                      std::max(0, bottom - top));
            return;
          }

          if constexpr (std::is_same_v<T, BindPipelineCommand>) {
            OpenGLPipeline *pipeline =
                this->device.findPipeline(cmd.pipeline);
            if (pipeline == nullptr)
              return;
            currentPipeline = pipeline;
            glUseProgram(pipeline->program);
            applyPipelineState(*pipeline);
            glBindVertexArray(pipeline->vao);

            for (const OpenGLPipelineBinding &binding : pipeline->bindings) {
              if (binding.type == DescriptorType::UniformBuffer) {
                glUniformBlockBinding(pipeline->program, binding.blockIndex,
                                      binding.glBinding);
              } else {
                glUniform1i(binding.location,
                            static_cast<GLint>(binding.glBinding));
              }
            }
            if (pipeline->hasPushConstants) {
              glUniformBlockBinding(pipeline->program,
                                    pipeline->pushConstantBlockIndex,
                                    pipeline->pushConstantGlBinding);
            }
            return;
          }

          if constexpr (std::is_same_v<T, BindVertexBufferCommand>) {
            vertexBuffers[cmd.binding] = BoundVertexBuffer{cmd.buffer,
                                                           cmd.offset};
            return;
          }

          if constexpr (std::is_same_v<T, BindIndexBufferCommand>) {
            if (cmd.format != IndexFormat::UInt32) {
              std::fprintf(stderr, "RHI: 目前只支持 uint32 索引\n");
              return;
            }
            indexBuffer = BoundIndexBuffer{cmd.buffer, cmd.offset, true};
            return;
          }

          if constexpr (std::is_same_v<T, BindDescriptorSetCommand>) {
            BoundSet bound;
            bound.handle = cmd.descriptorSet;
            bound.dynamicOffsets = cmd.dynamicOffsets;
            boundSets[cmd.set] = std::move(bound);
            return;
          }

          if constexpr (std::is_same_v<T, PushConstantsCommand>) {
            if (cmd.offset + cmd.data.size() > pushData.size())
              return;
            std::copy(cmd.data.begin(), cmd.data.end(),
                      pushData.begin() + cmd.offset);
            pushDirty = true;
            return;
          }

          if constexpr (std::is_same_v<T, DrawCommand>) {
            drawPrimitives(cmd.vertexCount, cmd.firstVertex, false);
            return;
          }

          if constexpr (std::is_same_v<T, DrawIndexedCommand>) {
            drawPrimitives(cmd.indexCount, cmd.firstIndex, true);
            return;
          }

          if constexpr (std::is_same_v<T, UpdateBufferCommand>) {
            OpenGLBuffer *buffer = this->device.findBuffer(cmd.buffer);
            if (buffer == nullptr || cmd.offset + cmd.data.size() > buffer->size)
              return;

            GLint previousVao = 0;
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
            if (buffer->target == GL_ELEMENT_ARRAY_BUFFER)
              glBindVertexArray(this->device.getScratchVao());
            glBindBuffer(buffer->target, buffer->id);
            glBufferSubData(buffer->target,
                            static_cast<GLintptr>(cmd.offset),
                            static_cast<GLsizeiptr>(cmd.data.size()),
                            cmd.data.data());
            glBindBuffer(buffer->target, 0);
            if (buffer->target == GL_ELEMENT_ARRAY_BUFFER)
              glBindVertexArray(static_cast<GLuint>(previousVao));
            return;
          }
        },
        command);
  }
}

} // namespace celeste::rhi::opengl
