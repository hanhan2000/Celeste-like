#include "engine/rhi/opengl/opengl_device.h"

#include "engine/rhi/opengl/opengl_command_list.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace celeste::rhi::opengl {

namespace {

GLenum toBufferTarget(BufferUsage usage) {
  if (hasFlag(usage, BufferUsage::Uniform))
    return GL_UNIFORM_BUFFER;
  if (hasFlag(usage, BufferUsage::Index))
    return GL_ELEMENT_ARRAY_BUFFER;
  return GL_ARRAY_BUFFER;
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

bool isUnsupportedSamplerType(GLenum type) {
  switch (type) {
  case GL_SAMPLER_1D:
  case GL_SAMPLER_3D:
  case GL_SAMPLER_CUBE:
  case GL_SAMPLER_1D_SHADOW:
  case GL_SAMPLER_2D_SHADOW:
  case GL_SAMPLER_1D_ARRAY:
  case GL_SAMPLER_2D_RECT:
  case GL_SAMPLER_1D_ARRAY_SHADOW:
  case GL_SAMPLER_2D_RECT_SHADOW:
  case GL_SAMPLER_2D_ARRAY:
  case GL_SAMPLER_2D_ARRAY_SHADOW:
  case GL_SAMPLER_CUBE_SHADOW:
  case GL_SAMPLER_2D_MULTISAMPLE:
  case GL_SAMPLER_2D_MULTISAMPLE_ARRAY:
    return true;
  default:
    return false;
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

bool reflectProgram(GLuint program, ShaderReflection &reflection) {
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
    if (glType == GL_SAMPLER_2D) {
      if (size > 1) {
        std::fprintf(stderr, "RHI: OpenGL 后端暂不支持 sampler 数组: %s\n",
                     name);
        return false;
      }
      reflection.textures.push_back(ShaderTextureBinding{name});
      continue;
    }
    if (isUnsupportedSamplerType(glType)) {
      std::fprintf(stderr, "RHI: OpenGL 后端暂不支持 sampler 类型 0x%x: %s\n",
                   glType, name);
      return false;
    }
  }

  std::sort(reflection.textures.begin(), reflection.textures.end(),
            [](const ShaderTextureBinding &a, const ShaderTextureBinding &b) {
              return a.name < b.name;
            });
  return true;
}

} // namespace

bool OpenGLDevice::initialize(const DeviceDesc &desc) {
  if (desc.nativeWindow == nullptr) {
    std::fprintf(stderr, "RHI: OpenGL 后端缺少原生窗口\n");
    return false;
  }

  glfwMakeContextCurrent(static_cast<GLFWwindow *>(desc.nativeWindow));
  if (glfwGetCurrentContext() == nullptr) {
    std::fprintf(stderr, "RHI: OpenGL context 绑定失败\n");
    return false;
  }
  if (!gladLoadGL(glfwGetProcAddress)) {
    std::fprintf(stderr, "RHI: glad 加载失败\n");
    return false;
  }

  GLint maxTextureUnits = 0;
  glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
  GLint maxUboBindings = 0;
  glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &maxUboBindings);
  GLint maxTextureSize = 0;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
  GLint uboAlignment = 0;
  glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &uboAlignment);

  this->caps.maxPushConstantSize = 128;
  this->caps.minUniformBufferOffsetAlignment =
      uboAlignment > 0 ? static_cast<std::uint64_t>(uboAlignment) : 256;
  this->caps.maxUniformBufferBindings =
      static_cast<std::uint32_t>(std::max(maxUboBindings, 0));
  this->caps.maxTextureUnits =
      static_cast<std::uint32_t>(std::max(maxTextureUnits, 0));
  this->caps.maxTextureSize =
      static_cast<std::uint32_t>(std::max(maxTextureSize, 0));

  this->auxTextureUnit = maxTextureUnits > 0 ? maxTextureUnits - 1 : 0;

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
  if (this->scratchVao != 0)
    glDeleteVertexArrays(1, &this->scratchVao);

  glfwMakeContextCurrent(nullptr);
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
  glBindVertexArray(this->scratchVao);
  glBindBuffer(target, id);
  glBufferData(target, static_cast<GLsizeiptr>(desc.size), data,
               desc.memory == MemoryAccess::HostVisible ? GL_DYNAMIC_DRAW
                                                         : GL_STATIC_DRAW);
  glBindBuffer(target, 0);
  glBindVertexArray(static_cast<GLuint>(previousVao));

  OpenGLBuffer buffer;
  buffer.id = id;
  buffer.target = target;
  buffer.size = desc.size;
  this->buffers.push_back(buffer);
  return BufferHandle{static_cast<std::uint32_t>(this->buffers.size() - 1)};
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
  return TextureHandle{static_cast<std::uint32_t>(this->textures.size() - 1)};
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
  return SamplerHandle{static_cast<std::uint32_t>(this->samplers.size() - 1)};
}

void OpenGLDevice::destroySampler(SamplerHandle handle) {
  OpenGLSampler *sampler = this->findSampler(handle);
  if (sampler == nullptr)
    return;

  glDeleteSamplers(1, &sampler->id);
  *sampler = OpenGLSampler{};
}

DescriptorSetLayoutHandle OpenGLDevice::createDescriptorSetLayout(
    const DescriptorSetLayoutDesc &desc) {
  OpenGLDescriptorSetLayout layout;
  layout.desc = desc;
  if (desc.bindings.empty())
    return {};

  std::unordered_set<std::uint32_t> usedBindings;
  std::unordered_set<std::string> usedNames;
  std::uint32_t dynamicIndex = 0;

  for (const DescriptorBindingDesc &binding : desc.bindings) {
    if (binding.name.empty()) {
      std::fprintf(stderr, "RHI: descriptor binding 缺少名字\n");
      return {};
    }
    if (!usedBindings.insert(binding.binding).second) {
      std::fprintf(stderr, "RHI: descriptor set binding 重复: %u\n",
                   binding.binding);
      return {};
    }
    if (!usedNames.insert(binding.name).second) {
      std::fprintf(stderr, "RHI: descriptor binding 名字重复: %s\n",
                   binding.name.c_str());
      return {};
    }
    if (binding.dynamicOffset && binding.type != DescriptorType::UniformBuffer) {
      std::fprintf(stderr, "RHI: 只有 uniform buffer 支持 dynamic offset\n");
      return {};
    }

    OpenGLDescriptorSetLayoutBinding stored;
    stored.name = binding.name;
    stored.binding = binding.binding;
    stored.type = binding.type;
    stored.dynamicOffset = binding.dynamicOffset;
    stored.dynamicIndex = dynamicIndex;
    if (binding.dynamicOffset)
      ++dynamicIndex;
    layout.bindings.push_back(std::move(stored));
  }

  std::sort(layout.bindings.begin(), layout.bindings.end(),
            [](const OpenGLDescriptorSetLayoutBinding &a,
               const OpenGLDescriptorSetLayoutBinding &b) {
              return a.binding < b.binding;
            });

  this->descriptorSetLayouts.push_back(std::move(layout));
  return DescriptorSetLayoutHandle{
      static_cast<std::uint32_t>(this->descriptorSetLayouts.size() - 1)};
}

void OpenGLDevice::destroyDescriptorSetLayout(
    DescriptorSetLayoutHandle handle) {
  if (handle.id == 0 || handle.id >= this->descriptorSetLayouts.size())
    return;
  this->descriptorSetLayouts[handle.id] = OpenGLDescriptorSetLayout{};
}

DescriptorSetHandle
OpenGLDevice::createDescriptorSet(const DescriptorSetDesc &desc) {
  OpenGLDescriptorSetLayout *layout =
      this->findDescriptorSetLayout(desc.layout);
  if (layout == nullptr)
    return {};

  OpenGLDescriptorSet set;
  set.layout = desc.layout;

  for (const DescriptorSetEntry &entry : desc.entries) {
    const auto found = std::find_if(
        layout->bindings.begin(), layout->bindings.end(),
        [&entry](const OpenGLDescriptorSetLayoutBinding &binding) {
          return binding.binding == entry.binding;
        });
    if (found == layout->bindings.end()) {
      std::fprintf(stderr, "RHI: descriptor set 中存在 layout 未声明的 binding: %u\n",
                   entry.binding);
      return {};
    }

    const bool isBuffer = std::holds_alternative<BufferBinding>(entry.value);
    if (isBuffer != (found->type == DescriptorType::UniformBuffer)) {
      std::fprintf(stderr, "RHI: descriptor set binding 类型不匹配: %u\n",
                   entry.binding);
      return {};
    }
    if (!set.entries.emplace(entry.binding, entry.value).second) {
      std::fprintf(stderr, "RHI: descriptor set binding 重复: %u\n",
                   entry.binding);
      return {};
    }
  }

  if (set.entries.size() != layout->bindings.size()) {
    std::fprintf(stderr, "RHI: descriptor set 缺少 binding\n");
    return {};
  }

  this->descriptorSets.push_back(std::move(set));
  return DescriptorSetHandle{
      static_cast<std::uint32_t>(this->descriptorSets.size() - 1)};
}

void OpenGLDevice::destroyDescriptorSet(DescriptorSetHandle handle) {
  if (handle.id == 0 || handle.id >= this->descriptorSets.size())
    return;
  this->descriptorSets[handle.id] = OpenGLDescriptorSet{};
}

bool OpenGLDevice::createShaderProgram(OpenGLShader &shader,
                                       const ShaderDesc &desc) {
  if (desc.stages.empty())
    return false;

  const GLuint program = glCreateProgram();
  for (const ShaderStageDesc &stageDesc : desc.stages) {
    if (stageDesc.format != ShaderFormat::GLSL) {
      std::fprintf(stderr, "RHI: OpenGL 后端只接受 GLSL 源码\n");
      glDeleteProgram(program);
      return false;
    }

    const GLenum type = stageDesc.stage == ShaderStage::Vertex
                            ? GL_VERTEX_SHADER
                            : GL_FRAGMENT_SHADER;
    const std::string source(stageDesc.bytecode.begin(),
                             stageDesc.bytecode.end());
    const GLuint stage = compileStage(type, source);
    if (stage == 0) {
      glDeleteProgram(program);
      return false;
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
    return false;
  }

  auto reflection = std::make_shared<ShaderReflection>();
  if (!reflectProgram(program, *reflection)) {
    glDeleteProgram(program);
    return false;
  }

  shader.program = program;
  shader.reflection = std::move(reflection);
  return true;
}

ShaderHandle OpenGLDevice::createShader(const ShaderDesc &desc) {
  OpenGLShader shader;
  if (!this->createShaderProgram(shader, desc))
    return {};

  this->shaders.push_back(std::move(shader));
  return ShaderHandle{static_cast<std::uint32_t>(this->shaders.size() - 1)};
}

void OpenGLDevice::destroyShader(ShaderHandle handle) {
  if (handle.id == 0 || handle.id >= this->shaders.size())
    return;

  OpenGLShader &shader = this->shaders[handle.id];
  if (shader.program != 0)
    glDeleteProgram(shader.program);
  shader = OpenGLShader{};
}

std::shared_ptr<const ShaderReflection>
OpenGLDevice::getShaderReflection(ShaderHandle handle) const {
  if (handle.id == 0 || handle.id >= this->shaders.size())
    return nullptr;

  const OpenGLShader &shader = this->shaders[handle.id];
  return shader.program != 0 ? shader.reflection : nullptr;
}

PipelineLayoutHandle
OpenGLDevice::createPipelineLayout(const PipelineLayoutDesc &desc) {
  OpenGLPipelineLayout layout;
  layout.desc = desc;
  layout.setLayouts = desc.setLayouts;

  std::unordered_set<std::string> usedNames;
  std::uint32_t nextUbo = 0;
  std::uint32_t nextTexture = 0;

  for (std::uint32_t setIndex = 0; setIndex < desc.setLayouts.size();
       ++setIndex) {
    OpenGLDescriptorSetLayout *setLayout =
        this->findDescriptorSetLayout(desc.setLayouts[setIndex]);
    if (setLayout == nullptr) {
      std::fprintf(stderr, "RHI: pipeline layout 引用了无效的 descriptor set layout\n");
      return {};
    }

    for (const OpenGLDescriptorSetLayoutBinding &binding :
         setLayout->bindings) {
      if (!usedNames.insert(binding.name).second) {
        std::fprintf(stderr, "RHI: pipeline layout 中资源名重复: %s\n",
                     binding.name.c_str());
        return {};
      }

      OpenGLPipelineLayoutBinding mapped;
      mapped.name = binding.name;
      mapped.set = setIndex;
      mapped.binding = binding.binding;
      mapped.type = binding.type;
      mapped.dynamicOffset = binding.dynamicOffset;
      mapped.dynamicIndex = binding.dynamicIndex;

      if (binding.type == DescriptorType::UniformBuffer) {
        if (nextUbo >= this->caps.maxUniformBufferBindings) {
          std::fprintf(stderr, "RHI: uniform buffer binding 超出上限\n");
          return {};
        }
        mapped.glBinding = nextUbo++;
      } else {
        if (nextTexture >= this->caps.maxTextureUnits) {
          std::fprintf(stderr, "RHI: texture unit 超出上限\n");
          return {};
        }
        mapped.glBinding = nextTexture++;
      }

      layout.bindings.push_back(std::move(mapped));
    }
  }

  if (desc.pushConstants) {
    const PushConstantRangeDesc &range = *desc.pushConstants;
    if (range.offset != 0) {
      std::fprintf(stderr, "RHI: OpenGL 后端暂不支持非零 push constant offset\n");
      return {};
    }
    if (range.size == 0 || range.size > this->caps.maxPushConstantSize) {
      std::fprintf(stderr, "RHI: push constant 大小无效\n");
      return {};
    }
    if (nextUbo >= this->caps.maxUniformBufferBindings) {
      std::fprintf(stderr, "RHI: push constant 缺少可用 UBO 槽位\n");
      return {};
    }
    layout.pushConstantGlBinding = nextUbo++;
    layout.pushConstants = range;
  }

  this->pipelineLayouts.push_back(std::move(layout));
  return PipelineLayoutHandle{
      static_cast<std::uint32_t>(this->pipelineLayouts.size() - 1)};
}

void OpenGLDevice::destroyPipelineLayout(PipelineLayoutHandle handle) {
  if (handle.id == 0 || handle.id >= this->pipelineLayouts.size())
    return;
  this->pipelineLayouts[handle.id] = OpenGLPipelineLayout{};
}

PipelineHandle OpenGLDevice::createPipeline(const PipelineDesc &desc) {
  OpenGLShader *shader = this->findShader(desc.shader);
  OpenGLPipelineLayout *layout = this->findPipelineLayout(desc.layout);
  if (shader == nullptr || layout == nullptr || shader->reflection == nullptr)
    return {};

  if (desc.target.sampleCount != 1) {
    std::fprintf(stderr, "RHI: OpenGL 后端当前只支持单采样管线\n");
    return {};
  }

  std::unordered_map<std::string, const OpenGLPipelineLayoutBinding *>
      layoutBindings;
  for (const OpenGLPipelineLayoutBinding &binding : layout->bindings)
    layoutBindings.emplace(binding.name, &binding);

  OpenGLPipeline pipeline;
  pipeline.program = shader->program;
  pipeline.layout = desc.layout;
  pipeline.setLayouts = layout->setLayouts;
  pipeline.vertexLayout = desc.vertexLayout;
  pipeline.topology = desc.topology;
  pipeline.blend = desc.blend;
  pipeline.cull = desc.cull;
  pipeline.depthTest = desc.depthTest;
  pipeline.depthWrite = desc.depthWrite;

  for (const ShaderUniformBlock &block : shader->reflection->uniformBlocks) {
    if (layout->pushConstants &&
        block.name == layout->pushConstants->blockName) {
      if (block.size > layout->pushConstants->size) {
        std::fprintf(stderr, "RHI: push constant 超过 layout 范围\n");
        return {};
      }
      const GLuint index = glGetUniformBlockIndex(shader->program, block.name.c_str());
      if (index == GL_INVALID_INDEX) {
        std::fprintf(stderr, "RHI: 无法定位 push constant block: %s\n",
                     block.name.c_str());
        return {};
      }
      pipeline.hasPushConstants = true;
      pipeline.pushConstantBlockIndex = index;
      pipeline.pushConstantGlBinding = layout->pushConstantGlBinding;
      continue;
    }

    const auto found = layoutBindings.find(block.name);
    if (found == layoutBindings.end() ||
        found->second->type != DescriptorType::UniformBuffer) {
      std::fprintf(stderr, "RHI: shader 使用的 uniform block 未在 layout 中声明: %s\n",
                   block.name.c_str());
      return {};
    }

    const GLuint index = glGetUniformBlockIndex(shader->program, block.name.c_str());
    if (index == GL_INVALID_INDEX) {
      std::fprintf(stderr, "RHI: 无法定位 uniform block: %s\n",
                   block.name.c_str());
      return {};
    }

    OpenGLPipelineBinding binding;
    binding.set = found->second->set;
    binding.binding = found->second->binding;
    binding.type = DescriptorType::UniformBuffer;
    binding.glBinding = found->second->glBinding;
    binding.dynamicOffset = found->second->dynamicOffset;
    binding.dynamicIndex = found->second->dynamicIndex;
    binding.blockIndex = index;
    pipeline.bindings.push_back(binding);
  }

  for (const ShaderTextureBinding &texture : shader->reflection->textures) {
    const auto found = layoutBindings.find(texture.name);
    if (found == layoutBindings.end() ||
        found->second->type != DescriptorType::SampledTexture) {
      std::fprintf(stderr, "RHI: shader 使用的 sampler 未在 layout 中声明: %s\n",
                   texture.name.c_str());
      return {};
    }

    const GLint location = glGetUniformLocation(shader->program,
                                                texture.name.c_str());
    if (location < 0) {
      std::fprintf(stderr, "RHI: 无法定位 sampler uniform: %s\n",
                   texture.name.c_str());
      return {};
    }

    OpenGLPipelineBinding binding;
    binding.set = found->second->set;
    binding.binding = found->second->binding;
    binding.type = DescriptorType::SampledTexture;
    binding.glBinding = found->second->glBinding;
    binding.location = location;
    pipeline.bindings.push_back(binding);
  }

  glGenVertexArrays(1, &pipeline.vao);
  glBindVertexArray(pipeline.vao);
  for (const VertexAttribute &attribute : desc.vertexLayout.attributes)
    glEnableVertexAttribArray(attribute.location);
  glBindVertexArray(0);

  this->pipelines.push_back(std::move(pipeline));
  return PipelineHandle{
      static_cast<std::uint32_t>(this->pipelines.size() - 1)};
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
  if (desc.sampleCount != 1) {
    std::fprintf(stderr, "RHI: OpenGL 后端当前只支持单采样渲染目标\n");
    return {};
  }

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
    TextureDesc colorDesc;
    colorDesc.width = desc.width;
    colorDesc.height = desc.height;
    colorDesc.format = desc.colorFormat;
    colorDesc.usage = TextureUsage::Sampled | TextureUsage::RenderTarget;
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
      TextureDesc depthDesc;
      depthDesc.width = desc.width;
      depthDesc.height = desc.height;
      depthDesc.format = desc.depthFormat;
      depthDesc.usage = TextureUsage::Sampled | TextureUsage::DepthStencil;
      target.depthTexture = this->createTexture(depthDesc, nullptr);
      if (!target.depthTexture)
        return fail();

      const OpenGLTexture *depth = this->findTexture(target.depthTexture);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                             depth->id, 0);
    } else {
      glGenRenderbuffers(1, &target.depthRenderbuffer);
      glBindRenderbuffer(GL_RENDERBUFFER, target.depthRenderbuffer);
      GLenum internalFormat = GL_DEPTH_COMPONENT24;
      if (desc.depthFormat == TextureFormat::Depth24)
        internalFormat = GL_DEPTH_COMPONENT24;
      glRenderbufferStorage(GL_RENDERBUFFER, internalFormat, desc.width,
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
      static_cast<std::uint32_t>(this->renderTargets.size() - 1)};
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

FrameResult OpenGLDevice::acquireNextImage(SwapChainHandle handle,
                                           std::uint32_t &imageIndex) {
  if (this->findSwapChain(handle) == nullptr)
    return FrameResult::Error;
  imageIndex = 0;
  return FrameResult::Success;
}

RenderTargetHandle OpenGLDevice::getSwapChainRenderTarget(
    SwapChainHandle handle, std::uint32_t imageIndex) const {
  (void)imageIndex;
  if (handle.id == 0 || handle.id >= this->swapChains.size())
    return {};
  return this->swapChains[handle.id].backBufferTarget;
}

FrameResult OpenGLDevice::submit(const SubmitInfo &info) {
  for (CommandList *commandList : info.commandLists) {
    if (commandList == nullptr)
      return FrameResult::Error;
    static_cast<OpenGLCommandList *>(commandList)->replay();
  }

  if (info.fence) {
    if (info.fence.id >= this->fences.size())
      return FrameResult::Error;

    if (this->fences[info.fence.id] != nullptr)
      glDeleteSync(this->fences[info.fence.id]);
    this->fences[info.fence.id] =
        glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  }

  if (info.presentSwapChain) {
    OpenGLSwapChain *swapChain =
        this->findSwapChain(info.presentSwapChain);
    if (swapChain == nullptr)
      return FrameResult::Error;
    if (swapChain->window != nullptr)
      glfwSwapBuffers(swapChain->window);
  }

  return FrameResult::Success;
}

void OpenGLDevice::resizeSwapChain(SwapChainHandle handle,
                                   std::uint32_t width,
                                   std::uint32_t height) {
  if (handle.id == 0 || handle.id >= this->swapChains.size() || width == 0 ||
      height == 0)
    return;

  const RenderTargetHandle targetHandle =
      this->swapChains[handle.id].backBufferTarget;
  if (targetHandle.id == 0 ||
      targetHandle.id >= this->renderTargets.size())
    return;

  this->renderTargets[targetHandle.id].width = static_cast<int>(width);
  this->renderTargets[targetHandle.id].height = static_cast<int>(height);
}

void OpenGLDevice::waitIdle() { glFinish(); }

FenceHandle OpenGLDevice::createFence() {
  this->fences.push_back(nullptr);
  return FenceHandle{static_cast<std::uint32_t>(this->fences.size() - 1)};
}

void OpenGLDevice::destroyFence(FenceHandle fence) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return;

  GLsync sync = this->fences[fence.id];
  if (sync != nullptr)
    glDeleteSync(sync);
  this->fences[fence.id] = nullptr;
}

bool OpenGLDevice::resetFence(FenceHandle fence) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return false;

  GLsync sync = this->fences[fence.id];
  if (sync != nullptr)
    glDeleteSync(sync);
  this->fences[fence.id] = nullptr;
  return true;
}

bool OpenGLDevice::waitFence(FenceHandle fence,
                             std::uint64_t timeoutNanoseconds) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return false;

  GLsync sync = this->fences[fence.id];
  if (sync == nullptr)
    return false;

  const GLenum status = glClientWaitSync(
      sync, GL_SYNC_FLUSH_COMMANDS_BIT,
      static_cast<GLuint64>(timeoutNanoseconds));
  return status == GL_ALREADY_SIGNALED || status == GL_CONDITION_SATISFIED;
}

bool OpenGLDevice::isFenceSignaled(FenceHandle fence) {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return false;

  GLsync sync = this->fences[fence.id];
  if (sync == nullptr)
    return false;

  GLint status = GL_UNSIGNALED;
  glGetSynciv(sync, GL_SYNC_STATUS, sizeof(status), nullptr, &status);
  return status == GL_SIGNALED;
}

SwapChainHandle OpenGLDevice::createSwapChain(const SwapChainDesc &desc) {
  GLFWwindow *window = static_cast<GLFWwindow *>(desc.nativeWindow);
  if (window == nullptr)
    return {};

  glfwSwapInterval(desc.vsync ? 1 : 0);

  int width = static_cast<int>(desc.width);
  int height = static_cast<int>(desc.height);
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
      RenderTargetHandle{static_cast<std::uint32_t>(this->renderTargets.size() - 1)};
  this->swapChains.push_back(swapChain);
  return SwapChainHandle{static_cast<std::uint32_t>(this->swapChains.size() - 1)};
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

OpenGLShader *OpenGLDevice::findShader(ShaderHandle handle) {
  if (handle.id == 0 || handle.id >= this->shaders.size() ||
      this->shaders[handle.id].program == 0)
    return nullptr;
  return &this->shaders[handle.id];
}

OpenGLPipelineLayout *OpenGLDevice::findPipelineLayout(
    PipelineLayoutHandle handle) {
  if (handle.id == 0 || handle.id >= this->pipelineLayouts.size())
    return nullptr;
  return &this->pipelineLayouts[handle.id];
}

OpenGLDescriptorSetLayout *OpenGLDevice::findDescriptorSetLayout(
    DescriptorSetLayoutHandle handle) {
  if (handle.id == 0 || handle.id >= this->descriptorSetLayouts.size() ||
      this->descriptorSetLayouts[handle.id].bindings.empty())
    return nullptr;
  return &this->descriptorSetLayouts[handle.id];
}

OpenGLDescriptorSet *OpenGLDevice::findDescriptorSet(
    DescriptorSetHandle handle) {
  if (handle.id == 0 || handle.id >= this->descriptorSets.size())
    return nullptr;
  return &this->descriptorSets[handle.id];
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

OpenGLSwapChain *OpenGLDevice::findSwapChain(SwapChainHandle handle) {
  if (handle.id == 0 || handle.id >= this->swapChains.size() ||
      this->swapChains[handle.id].window == nullptr)
    return nullptr;
  return &this->swapChains[handle.id];
}

GLsync OpenGLDevice::findFence(FenceHandle fence) const {
  if (fence.id == 0 || fence.id >= this->fences.size())
    return nullptr;
  return this->fences[fence.id];
}

} // namespace celeste::rhi::opengl

namespace celeste::rhi {

std::unique_ptr<RenderDevice> createRenderDevice(const DeviceDesc &desc) {
  if (desc.backend != Backend::OpenGL) {
    std::fprintf(stderr, "RHI: 暂不支持该渲染后端\n");
    return nullptr;
  }

  auto device = std::make_unique<opengl::OpenGLDevice>();
  if (!device->initialize(desc))
    return nullptr;
  return device;
}

} // namespace celeste::rhi
