#include "engine/rhi/opengl/opengl_device.h"

#include "engine/rhi/opengl/opengl_command_list.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

namespace celeste::rhi::opengl {

namespace {

GLenum toBufferTarget(BufferUsage usage) {
  switch (usage) {
  case BufferUsage::Vertex:
    return GL_ARRAY_BUFFER;
  case BufferUsage::Index:
    return GL_ELEMENT_ARRAY_BUFFER;
  case BufferUsage::Uniform:
    return GL_UNIFORM_BUFFER;
  }
  return 0;
}

GLint toGLFilter(Filter filter) {
  return filter == Filter::Linear ? GL_LINEAR : GL_NEAREST;
}

GLint toGLWrap(WrapMode wrap) {
  switch (wrap) {
  case WrapMode::Repeat:
    return GL_REPEAT;
  case WrapMode::ClampToEdge:
    return GL_CLAMP_TO_EDGE;
  case WrapMode::ClampToBorder:
    return GL_CLAMP_TO_BORDER;
  }
  return GL_CLAMP_TO_EDGE;
}

GLuint compileStage(GLenum type, const std::string &source) {
  const GLuint shader = glCreateShader(type);
  const char *code = source.c_str();
  glShaderSource(shader, 1, &code, nullptr);
  glCompileShader(shader);

  GLint ok = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (ok == GL_TRUE)
    return shader;

  char log[1024] = {};
  GLsizei length = 0;
  glGetShaderInfoLog(shader, sizeof(log), &length, log);
  std::fprintf(stderr, "RHI: shader 编译失败:\n%.*s\n",
               static_cast<int>(length), log);
  glDeleteShader(shader);
  return 0;
}

std::optional<ShaderUniformType> toUniformType(GLenum type) {
  switch (type) {
  case GL_FLOAT:
    return ShaderUniformType::Float;
  case GL_INT:
  case GL_BOOL:
    return ShaderUniformType::Int;
  case GL_FLOAT_VEC2:
    return ShaderUniformType::Vec2;
  case GL_FLOAT_VEC3:
    return ShaderUniformType::Vec3;
  case GL_FLOAT_VEC4:
    return ShaderUniformType::Vec4;
  case GL_FLOAT_MAT3:
    return ShaderUniformType::Mat3;
  case GL_FLOAT_MAT4:
    return ShaderUniformType::Mat4;
  default:
    return std::nullopt;
  }
}

std::string activeUniformBlockName(GLuint program, GLuint blockIndex) {
  GLint length = 0;
  glGetActiveUniformBlockiv(program, blockIndex, GL_UNIFORM_BLOCK_NAME_LENGTH,
                            &length);

  std::string name(static_cast<std::size_t>(std::max(length, 0)), '\0');
  if (length > 0)
    glGetActiveUniformBlockName(program, blockIndex, length, nullptr,
                                name.data());
  if (!name.empty() && name.back() == '\0')
    name.pop_back();
  return name;
}

std::string activeUniformName(GLuint program, GLuint uniformIndex) {
  char name[256] = {};
  GLint length = 0;
  glGetActiveUniformName(program, uniformIndex, sizeof(name), &length, name);
  return std::string(name);
}

ShaderReflection reflectProgram(GLuint program) {
  ShaderReflection reflection;

  GLint blockCount = 0;
  glGetProgramiv(program, GL_ACTIVE_UNIFORM_BLOCKS, &blockCount);
  for (GLint blockIndex = 0; blockIndex < blockCount; ++blockIndex) {
    ShaderUniformBlock block;
    block.name = activeUniformBlockName(
        program, static_cast<GLuint>(blockIndex));

    GLint blockSize = 0;
    glGetActiveUniformBlockiv(program, static_cast<GLuint>(blockIndex),
                              GL_UNIFORM_BLOCK_DATA_SIZE, &blockSize);
    block.size = static_cast<std::uint32_t>(std::max(blockSize, 0));

    GLint activeCount = 0;
    glGetActiveUniformBlockiv(program, static_cast<GLuint>(blockIndex),
                              GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS, &activeCount);
    std::vector<GLint> indices(static_cast<std::size_t>(std::max(activeCount, 0)));
    if (!indices.empty()) {
      glGetActiveUniformBlockiv(
          program, static_cast<GLuint>(blockIndex),
          GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES, indices.data());
    }

    for (GLint rawIndex : indices) {
      const GLuint uniformIndex = static_cast<GLuint>(rawIndex);
      std::string memberName = activeUniformName(program, uniformIndex);
      const std::string prefix = block.name + ".";
      if (memberName.rfind(prefix, 0) == 0)
        memberName = memberName.substr(prefix.size());

      GLint glType = 0;
      GLint offset = 0;
      GLint arrayCount = 1;
      GLint arrayStride = 0;
      GLint matrixStride = 0;
      glGetActiveUniformsiv(program, 1, &uniformIndex, GL_UNIFORM_TYPE, &glType);
      glGetActiveUniformsiv(program, 1, &uniformIndex, GL_UNIFORM_OFFSET,
                            &offset);
      glGetActiveUniformsiv(program, 1, &uniformIndex, GL_UNIFORM_SIZE,
                            &arrayCount);
      glGetActiveUniformsiv(program, 1, &uniformIndex, GL_UNIFORM_ARRAY_STRIDE,
                            &arrayStride);
      glGetActiveUniformsiv(program, 1, &uniformIndex, GL_UNIFORM_MATRIX_STRIDE,
                            &matrixStride);

      block.members.push_back(ShaderUniformMember{
          std::move(memberName),
          toUniformType(static_cast<GLenum>(glType))
              .value_or(ShaderUniformType::Unknown),
          static_cast<std::uint32_t>(std::max(offset, 0)),
          static_cast<std::uint32_t>(std::max(arrayCount, 1)),
          static_cast<std::uint32_t>(std::max(arrayStride, 0)),
          static_cast<std::uint32_t>(std::max(matrixStride, 0)),
      });
    }

    reflection.uniformBlocks.push_back(std::move(block));
  }

  GLint uniformCount = 0;
  glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &uniformCount);
  for (GLint i = 0; i < uniformCount; ++i) {
    GLint size = 0;
    GLenum glType = 0;
    char name[256] = {};
    GLsizei length = 0;
    glGetActiveUniform(program, static_cast<GLuint>(i), sizeof(name),
                       &length, &size, &glType, name);
    if (glType != GL_SAMPLER_2D)
      continue;
    reflection.textures.push_back(ShaderTextureBinding{name, 0});
  }

  std::sort(reflection.textures.begin(), reflection.textures.end(),
            [](const ShaderTextureBinding &a, const ShaderTextureBinding &b) {
              return a.name < b.name;
            });
  for (std::uint32_t i = 0; i < reflection.textures.size(); ++i)
    reflection.textures[i].slot = i;

  return reflection;
}

} // namespace

bool OpenGLDevice::initialize(bool vsync) {
  if (!gladLoadGL(glfwGetProcAddress)) {
    std::fprintf(stderr, "RHI: glad 加载失败\n");
    return false;
  }

  glfwSwapInterval(vsync ? 1 : 0);

  GLint maxTextureUnits = 0;
  glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
  this->auxTextureUnit = maxTextureUnits > 0 ? maxTextureUnits - 1 : 0;

  glGenBuffers(1, &this->pushConstantBuffer);
  glBindBuffer(GL_UNIFORM_BUFFER, this->pushConstantBuffer);
  glBufferData(GL_UNIFORM_BUFFER, PUSH_CONSTANT_MAX_SIZE, nullptr,
               GL_DYNAMIC_DRAW);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);

  glGenVertexArrays(1, &this->scratchVao);
  return true;
}

OpenGLDevice::~OpenGLDevice() {
  for (GLsync &sync : this->fences) {
    if (sync != nullptr)
      glDeleteSync(sync);
  }
  this->fences.clear();
  for (const OpenGLPipeline &pipeline : this->pipelines) {
    if (pipeline.vao != 0)
      glDeleteVertexArrays(1, &pipeline.vao);
  }
  for (const OpenGLShader &shader : this->shaders) {
    if (shader.program != 0)
      glDeleteProgram(shader.program);
  }
  for (const OpenGLRenderTarget &target : this->renderTargets) {
    if (target.depthRenderbuffer != 0)
      glDeleteRenderbuffers(1, &target.depthRenderbuffer);
    if (target.fbo != 0)
      glDeleteFramebuffers(1, &target.fbo);
  }
  for (const OpenGLTexture &texture : this->textures) {
    if (texture.id != 0)
      glDeleteTextures(1, &texture.id);
  }
  for (const OpenGLBuffer &buffer : this->buffers) {
    if (buffer.id != 0)
      glDeleteBuffers(1, &buffer.id);
  }
  for (const OpenGLSampler &sampler : this->samplers) {
    if (sampler.id != 0)
      glDeleteSamplers(1, &sampler.id);
  }
  if (this->pushConstantBuffer != 0)
    glDeleteBuffers(1, &this->pushConstantBuffer);
  if (this->scratchVao != 0)
    glDeleteVertexArrays(1, &this->scratchVao);
}

BufferHandle OpenGLDevice::createBuffer(const BufferDesc &desc,
                                        const void *data) {
  if (desc.size == 0)
    return {};

  const GLenum target = toBufferTarget(desc.usage);
  GLuint id = 0;
  glGenBuffers(1, &id);

  GLint previousVao = 0;
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
  // Core profile 下 ELEMENT_ARRAY_BUFFER 的绑定属于 VAO 状态
  glBindVertexArray(this->scratchVao);
  glBindBuffer(target, id);
  glBufferData(target, static_cast<GLsizeiptr>(desc.size), data,
               desc.dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
  glBindBuffer(target, 0);
  glBindVertexArray(static_cast<GLuint>(previousVao));

  OpenGLBuffer buffer;
  buffer.id = id;
  buffer.target = target;
  buffer.size = desc.size;
  this->buffers.push_back(buffer);
  return BufferHandle{static_cast<uint32_t>(this->buffers.size() - 1)};
}

void OpenGLDevice::destroyBuffer(BufferHandle handle) {
  OpenGLBuffer *buffer = this->findBuffer(handle);
  if (buffer == nullptr)
    return;

  glDeleteBuffers(1, &buffer->id);
  *buffer = OpenGLBuffer{};
}

TextureHandle OpenGLDevice::createTexture(const TextureDesc &desc,
                                          const void *pixels) {
  if (desc.width <= 0 || desc.height <= 0)
    return {};

  GLint previousActive = GL_TEXTURE0;
  glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActive);
  glActiveTexture(GL_TEXTURE0 + this->auxTextureUnit);

  GLuint id = 0;
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_2D, id);

  switch (desc.format) {
  case TextureFormat::RGBA8:
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, desc.width, desc.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    break;
  case TextureFormat::RGBA16F:
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, desc.width, desc.height, 0,
                 GL_RGBA, GL_FLOAT, pixels);
    break;
  case TextureFormat::Depth24:
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, desc.width,
                 desc.height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    break;
  }

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(previousActive);

  OpenGLTexture texture;
  texture.id = id;
  this->textures.push_back(texture);
  return TextureHandle{static_cast<uint32_t>(this->textures.size() - 1)};
}

void OpenGLDevice::destroyTexture(TextureHandle handle) {
  OpenGLTexture *texture = this->findTexture(handle);
  if (texture == nullptr)
    return;

  glDeleteTextures(1, &texture->id);
  *texture = OpenGLTexture{};
}

SamplerHandle OpenGLDevice::createSampler(const SamplerDesc &desc) {
  GLuint id = 0;
  glGenSamplers(1, &id);
  glSamplerParameteri(id, GL_TEXTURE_MIN_FILTER, toGLFilter(desc.minFilter));
  glSamplerParameteri(id, GL_TEXTURE_MAG_FILTER, toGLFilter(desc.magFilter));
  glSamplerParameteri(id, GL_TEXTURE_WRAP_S, toGLWrap(desc.wrapU));
  glSamplerParameteri(id, GL_TEXTURE_WRAP_T, toGLWrap(desc.wrapV));

  const float border = desc.borderWhite ? 1.0f : 0.0f;
  const float borderColor[4] = {border, border, border, border};
  glSamplerParameterfv(id, GL_TEXTURE_BORDER_COLOR, borderColor);

  OpenGLSampler sampler;
  sampler.id = id;
  this->samplers.push_back(sampler);
  return SamplerHandle{static_cast<uint32_t>(this->samplers.size() - 1)};
}

void OpenGLDevice::destroySampler(SamplerHandle handle) {
  OpenGLSampler *sampler = this->findSampler(handle);
  if (sampler == nullptr)
    return;

  glDeleteSamplers(1, &sampler->id);
  *sampler = OpenGLSampler{};
}

bool OpenGLDevice::configureBindings(GLuint program, const ShaderDesc &desc,
                                     ShaderReflection &reflection) {
  glUseProgram(program);

  if (desc.pushConstantSize > PUSH_CONSTANT_MAX_SIZE) {
    std::fprintf(stderr, "RHI: push constant 超过 %u 字节\n",
                 PUSH_CONSTANT_MAX_SIZE);
    glUseProgram(0);
    return false;
  }

  const ShaderUniformBlock *pushBlock = nullptr;
  for (const ShaderUniformBlock &block : reflection.uniformBlocks) {
    if (block.name == PUSH_CONSTANT_BLOCK)
      pushBlock = &block;
  }

  if (pushBlock != nullptr) {
    if (pushBlock->size > PUSH_CONSTANT_MAX_SIZE) {
      std::fprintf(stderr, "RHI: push constant 超过 %u 字节\n",
                   PUSH_CONSTANT_MAX_SIZE);
      glUseProgram(0);
      return false;
    }

    const GLuint index = glGetUniformBlockIndex(program, PUSH_CONSTANT_BLOCK);
    if (index == GL_INVALID_INDEX) {
      std::fprintf(stderr, "RHI: shader 中缺少 %s uniform block\n",
                   PUSH_CONSTANT_BLOCK);
      glUseProgram(0);
      return false;
    }
    glUniformBlockBinding(program, index, 0);
  } else if (desc.pushConstantSize > 0) {
    std::fprintf(stderr, "RHI: shader 中缺少 %s uniform block\n",
                 PUSH_CONSTANT_BLOCK);
    glUseProgram(0);
    return false;
  }

  for (const UniformBufferBindingDesc &binding : desc.uniformBuffers) {
    if (binding.slot == 0) {
      std::fprintf(stderr, "RHI: uniform buffer 槽 0 预留给 PushConstants\n");
      glUseProgram(0);
      return false;
    }

    const GLuint index = glGetUniformBlockIndex(program, binding.name.c_str());
    // ShaderDesc 描述的是 pipeline
    // layout，同一布局可复用在未使用全部绑定的变体上
    if (index == GL_INVALID_INDEX)
      continue;
    glUniformBlockBinding(program, index, binding.slot);
  }

  std::vector<bool> usedSlots(
      reflection.textures.size() + desc.textures.size() + 1, false);
  for (const TextureBindingDesc &binding : desc.textures) {
    if (binding.slot >= usedSlots.size())
      usedSlots.resize(static_cast<std::size_t>(binding.slot) + 1, false);
    usedSlots[binding.slot] = true;
  }

  for (ShaderTextureBinding &texture : reflection.textures) {
    std::uint32_t slot = 0;
    bool explicitBinding = false;
    for (const TextureBindingDesc &binding : desc.textures) {
      if (binding.name != texture.name)
        continue;

      slot = binding.slot;
      explicitBinding = true;
      break;
    }

    if (!explicitBinding) {
      while (slot < usedSlots.size() && usedSlots[slot])
        ++slot;
      if (slot >= usedSlots.size())
        usedSlots.push_back(true);
      else
        usedSlots[slot] = true;
    }

    texture.slot = slot;
    const GLint location =
        glGetUniformLocation(program, texture.name.c_str());
    if (location >= 0)
      glUniform1i(location, static_cast<GLint>(slot));
  }

  glUseProgram(0);
  return true;
}

ShaderHandle OpenGLDevice::createShader(const ShaderDesc &desc) {
  if (desc.stages.empty())
    return {};

  const GLuint program = glCreateProgram();
  for (const ShaderStageDesc &stageDesc : desc.stages) {
    if (stageDesc.format != ShaderFormat::GLSL) {
      std::fprintf(stderr, "RHI: OpenGL 后端只接受 GLSL 源码\n");
      glDeleteProgram(program);
      return {};
    }

    const GLenum type = stageDesc.stage == ShaderStage::Vertex
                            ? GL_VERTEX_SHADER
                            : GL_FRAGMENT_SHADER;
    const GLuint stage = compileStage(type, stageDesc.source);
    if (stage == 0) {
      glDeleteProgram(program);
      return {};
    }
    glAttachShader(program, stage);
    glDeleteShader(stage);
  }

  glLinkProgram(program);
  GLint linked = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  if (linked != GL_TRUE) {
    char log[1024] = {};
    GLsizei length = 0;
    glGetProgramInfoLog(program, sizeof(log), &length, log);
    std::fprintf(stderr, "RHI: shader 链接失败:\n%.*s\n",
                 static_cast<int>(length), log);
    glDeleteProgram(program);
    return {};
  }

  ShaderReflection reflection = reflectProgram(program);
  if (!this->configureBindings(program, desc, reflection)) {
    glDeleteProgram(program);
    return {};
  }

  OpenGLShader shader;
  shader.program = program;
  shader.reflection = std::move(reflection);
  this->shaders.push_back(std::move(shader));
  return ShaderHandle{static_cast<uint32_t>(this->shaders.size() - 1)};
}

void OpenGLDevice::destroyShader(ShaderHandle handle) {
  if (handle.id == 0 || handle.id >= this->shaders.size())
    return;

  OpenGLShader &shader = this->shaders[handle.id];
  if (shader.program != 0)
    glDeleteProgram(shader.program);
  shader = OpenGLShader{};
}

const ShaderReflection *
OpenGLDevice::getShaderReflection(ShaderHandle handle) const {
  if (handle.id == 0 || handle.id >= this->shaders.size())
    return nullptr;

  const OpenGLShader &shader = this->shaders[handle.id];
  return shader.program != 0 ? &shader.reflection : nullptr;
}

PipelineHandle OpenGLDevice::createPipeline(const PipelineDesc &desc) {
  if (!desc.shader || desc.shader.id >= this->shaders.size())
    return {};

  const OpenGLShader &shader = this->shaders[desc.shader.id];
  if (shader.program == 0)
    return {};

  GLuint vao = 0;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  for (const VertexAttribute &attribute : desc.vertexLayout.attributes)
    glEnableVertexAttribArray(attribute.location);
  glBindVertexArray(0);

  OpenGLPipeline pipeline;
  pipeline.program = shader.program;
  pipeline.vao = vao;
  pipeline.vertexLayout = desc.vertexLayout;
  pipeline.topology = desc.topology;
  pipeline.blend = desc.blend;
  pipeline.cull = desc.cull;
  pipeline.depthTest = desc.depthTest;
  pipeline.depthWrite = desc.depthWrite;
  this->pipelines.push_back(pipeline);
  return PipelineHandle{static_cast<uint32_t>(this->pipelines.size() - 1)};
}

void OpenGLDevice::destroyPipeline(PipelineHandle handle) {
  OpenGLPipeline *pipeline = this->findPipeline(handle);
  if (pipeline == nullptr)
    return;

  if (pipeline->vao != 0)
    glDeleteVertexArrays(1, &pipeline->vao);
  *pipeline = OpenGLPipeline{};
}

RenderTargetHandle
OpenGLDevice::createRenderTarget(const RenderTargetDesc &desc) {
  if (desc.width <= 0 || desc.height <= 0)
    return {};

  OpenGLRenderTarget target;
  target.valid = true;
  target.width = desc.width;
  target.height = desc.height;
  target.hasColor = desc.hasColor;
  target.hasDepth = desc.hasDepth;

  glGenFramebuffers(1, &target.fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);

  auto fail = [&]() {
    if (target.depthRenderbuffer != 0)
      glDeleteRenderbuffers(1, &target.depthRenderbuffer);
    if (target.fbo != 0)
      glDeleteFramebuffers(1, &target.fbo);
    if (target.colorTexture)
      this->destroyTexture(target.colorTexture);
    if (target.depthTexture)
      this->destroyTexture(target.depthTexture);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return RenderTargetHandle{};
  };

  if (desc.hasColor) {
    const TextureDesc colorDesc{desc.width, desc.height, desc.colorFormat, true,
                                true};
    target.colorTexture = this->createTexture(colorDesc, nullptr);
    if (!target.colorTexture)
      return fail();

    const OpenGLTexture *color = this->findTexture(target.colorTexture);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           color->id, 0);
  } else {
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
  }

  if (desc.hasDepth) {
    if (desc.depthSampled) {
      const TextureDesc depthDesc{desc.width, desc.height,
                                  TextureFormat::Depth24, true, true};
      target.depthTexture = this->createTexture(depthDesc, nullptr);
      if (!target.depthTexture)
        return fail();

      const OpenGLTexture *depth = this->findTexture(target.depthTexture);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                             depth->id, 0);
    } else {
      glGenRenderbuffers(1, &target.depthRenderbuffer);
      glBindRenderbuffer(GL_RENDERBUFFER, target.depthRenderbuffer);
      glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, desc.width,
                            desc.height);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                GL_RENDERBUFFER, target.depthRenderbuffer);
      glBindRenderbuffer(GL_RENDERBUFFER, 0);
    }
  }

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::fprintf(stderr, "RHI: OpenGL framebuffer 不完整\n");
    return fail();
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  this->renderTargets.push_back(target);
  return RenderTargetHandle{
      static_cast<uint32_t>(this->renderTargets.size() - 1)};
}

void OpenGLDevice::destroyRenderTarget(RenderTargetHandle handle) {
  OpenGLRenderTarget *target = this->findRenderTarget(handle);
  if (target == nullptr)
    return;

  if (!target->backBuffer) {
    if (target->depthRenderbuffer != 0)
      glDeleteRenderbuffers(1, &target->depthRenderbuffer);
    if (target->fbo != 0)
      glDeleteFramebuffers(1, &target->fbo);
    if (target->colorTexture)
      this->destroyTexture(target->colorTexture);
    if (target->depthTexture)
      this->destroyTexture(target->depthTexture);
  }
  *target = OpenGLRenderTarget{};
}

TextureHandle
OpenGLDevice::getRenderTargetColorTexture(RenderTargetHandle handle) const {
  if (handle.id == 0 || handle.id >= this->renderTargets.size())
    return {};
  const OpenGLRenderTarget &target = this->renderTargets[handle.id];
  return target.valid ? target.colorTexture : TextureHandle{};
}

TextureHandle
OpenGLDevice::getRenderTargetDepthTexture(RenderTargetHandle handle) const {
  if (handle.id == 0 || handle.id >= this->renderTargets.size())
    return {};
  const OpenGLRenderTarget &target = this->renderTargets[handle.id];
  return target.valid ? target.depthTexture : TextureHandle{};
}

int OpenGLDevice::getRenderTargetWidth(RenderTargetHandle handle) const {
  if (handle.id == 0 || handle.id >= this->renderTargets.size())
    return 0;
  const OpenGLRenderTarget &target = this->renderTargets[handle.id];
  return target.valid ? target.width : 0;
}

int OpenGLDevice::getRenderTargetHeight(RenderTargetHandle handle) const {
  if (handle.id == 0 || handle.id >= this->renderTargets.size())
    return 0;
  const OpenGLRenderTarget &target = this->renderTargets[handle.id];
  return target.valid ? target.height : 0;
}

std::unique_ptr<CommandList> OpenGLDevice::createCommandList() {
  return std::make_unique<OpenGLCommandList>(*this);
}

void OpenGLDevice::submit(CommandList &) { glFlush(); }

void OpenGLDevice::submit(CommandList &, FenceHandle) { glFlush(); }

FenceHandle OpenGLDevice::createFence() {
  GLsync sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  if (sync == nullptr)
    return {};

  this->fences.push_back(sync);
  return FenceHandle{static_cast<uint32_t>(this->fences.size() - 1)};
}

void OpenGLDevice::destroyFence(FenceHandle fence) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return;

  GLsync sync = this->fences[fence.id];
  if (sync != nullptr)
    glDeleteSync(sync);

  this->fences[fence.id] = nullptr;
}

bool OpenGLDevice::waitFence(FenceHandle fence, uint64_t timeoutNanoseconds) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return true;

  GLsync sync = this->fences[fence.id];
  if (sync == nullptr)
    return true;

  const GLenum status = glClientWaitSync(
      sync, GL_SYNC_FLUSH_COMMANDS_BIT,
      static_cast<GLuint64>(timeoutNanoseconds));
  return status == GL_ALREADY_SIGNALED || status == GL_CONDITION_SATISFIED;
}

bool OpenGLDevice::isFenceSignaled(FenceHandle fence) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return true;

  GLsync sync = this->fences[fence.id];
  if (sync == nullptr)
    return true;

  GLint status = GL_UNSIGNALED;
  glGetSynciv(sync, GL_SYNC_STATUS, sizeof(status), nullptr, &status);
  return status == GL_SIGNALED;
}

SwapChainHandle OpenGLDevice::createSwapChain(const SwapChainDesc &desc) {
  GLFWwindow *window = static_cast<GLFWwindow *>(desc.nativeWindow);
  if (window == nullptr)
    return {};

  int width = desc.width;
  int height = desc.height;
  if (width <= 0 || height <= 0)
    glfwGetFramebufferSize(window, &width, &height);

  OpenGLRenderTarget backBuffer;
  backBuffer.valid = true;
  backBuffer.backBuffer = true;
  backBuffer.fbo = 0;
  backBuffer.width = width;
  backBuffer.height = height;
  backBuffer.hasColor = true;
  backBuffer.hasDepth = false;
  this->renderTargets.push_back(backBuffer);

  OpenGLSwapChain swapChain;
  swapChain.window = window;
  swapChain.backBufferTarget =
      RenderTargetHandle{static_cast<uint32_t>(this->renderTargets.size() - 1)};
  this->swapChains.push_back(swapChain);
  return SwapChainHandle{static_cast<uint32_t>(this->swapChains.size() - 1)};
}

void OpenGLDevice::destroySwapChain(SwapChainHandle handle) {
  if (handle.id == 0 || handle.id >= this->swapChains.size())
    return;

  OpenGLSwapChain &swapChain = this->swapChains[handle.id];
  if (swapChain.backBufferTarget.id != 0 &&
      swapChain.backBufferTarget.id < this->renderTargets.size())
    this->renderTargets[swapChain.backBufferTarget.id] = OpenGLRenderTarget{};
  swapChain = OpenGLSwapChain{};
}

RenderTargetHandle
OpenGLDevice::getSwapChainRenderTarget(SwapChainHandle handle) const {
  if (handle.id == 0 || handle.id >= this->swapChains.size())
    return {};
  return this->swapChains[handle.id].backBufferTarget;
}

bool OpenGLDevice::beginFrame(SwapChainHandle handle) {
  if (handle.id == 0 || handle.id >= this->swapChains.size())
    return false;

  OpenGLSwapChain &swapChain = this->swapChains[handle.id];
  if (swapChain.window == nullptr || swapChain.backBufferTarget.id == 0 ||
      swapChain.backBufferTarget.id >= this->renderTargets.size())
    return false;

  OpenGLRenderTarget &target =
      this->renderTargets[swapChain.backBufferTarget.id];
  return target.width > 0 && target.height > 0;
}

void OpenGLDevice::resizeSwapChain(SwapChainHandle handle, int width,
                                   int height) {
  if (handle.id == 0 || handle.id >= this->swapChains.size() ||
      width <= 0 || height <= 0)
    return;

  const RenderTargetHandle targetHandle =
      this->swapChains[handle.id].backBufferTarget;
  if (targetHandle.id == 0 ||
      targetHandle.id >= this->renderTargets.size())
    return;

  this->renderTargets[targetHandle.id].width = width;
  this->renderTargets[targetHandle.id].height = height;
}

void OpenGLDevice::present(SwapChainHandle handle) {
  if (handle.id == 0 || handle.id >= this->swapChains.size())
    return;

  GLFWwindow *window = this->swapChains[handle.id].window;
  if (window != nullptr)
    glfwSwapBuffers(window);
}

OpenGLBuffer *OpenGLDevice::findBuffer(BufferHandle handle) {
  if (handle.id == 0 || handle.id >= this->buffers.size() ||
      this->buffers[handle.id].id == 0)
    return nullptr;
  return &this->buffers[handle.id];
}

OpenGLTexture *OpenGLDevice::findTexture(TextureHandle handle) {
  if (handle.id == 0 || handle.id >= this->textures.size() ||
      this->textures[handle.id].id == 0)
    return nullptr;
  return &this->textures[handle.id];
}

OpenGLSampler *OpenGLDevice::findSampler(SamplerHandle handle) {
  if (handle.id == 0 || handle.id >= this->samplers.size() ||
      this->samplers[handle.id].id == 0)
    return nullptr;
  return &this->samplers[handle.id];
}

OpenGLPipeline *OpenGLDevice::findPipeline(PipelineHandle handle) {
  if (handle.id == 0 || handle.id >= this->pipelines.size() ||
      this->pipelines[handle.id].vao == 0)
    return nullptr;
  return &this->pipelines[handle.id];
}

OpenGLRenderTarget *OpenGLDevice::findRenderTarget(RenderTargetHandle handle) {
  if (handle.id == 0 || handle.id >= this->renderTargets.size() ||
      !this->renderTargets[handle.id].valid)
    return nullptr;
  return &this->renderTargets[handle.id];
}

} // namespace celeste::rhi::opengl

namespace celeste::rhi {

std::unique_ptr<RenderDevice> createRenderDevice(Backend backend, bool vsync) {
  if (backend != Backend::OpenGL) {
    std::fprintf(stderr, "RHI: 暂不支持该渲染后端\n");
    return nullptr;
  }

  auto device = std::make_unique<opengl::OpenGLDevice>();
  if (!device->initialize(vsync))
    return nullptr;
  return device;
}

} // namespace celeste::rhi
