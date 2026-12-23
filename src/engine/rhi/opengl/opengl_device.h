#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/rhi/resource_table.h"

#include <glad/gl.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct GLFWwindow;

namespace celeste::rhi::opengl {

struct OpenGLBuffer {
  GLuint id = 0;
  GLenum target = 0;
  std::uint64_t size = 0;
};

struct OpenGLTexture {
  GLuint id = 0;
};

struct OpenGLSampler {
  GLuint id = 0;
};

struct OpenGLShader {
  GLuint program = 0;
  std::shared_ptr<const ShaderReflection> reflection;
};

struct OpenGLDescriptorSetLayoutBinding {
  std::string name;
  std::uint32_t binding = 0;
  DescriptorType type = DescriptorType::UniformBuffer;
  bool dynamicOffset = false;
  std::uint32_t dynamicIndex = 0;
};

struct OpenGLDescriptorSetLayout {
  DescriptorSetLayoutDesc desc;
  std::vector<OpenGLDescriptorSetLayoutBinding> bindings;
};

struct OpenGLDescriptorSet {
  DescriptorSetLayoutHandle layout;
  std::unordered_map<std::uint32_t, DescriptorValue> entries;
};

struct OpenGLPipelineLayoutBinding {
  std::string name;
  std::uint32_t set = 0;
  std::uint32_t binding = 0;
  DescriptorType type = DescriptorType::UniformBuffer;
  std::uint32_t glBinding = 0;
  bool dynamicOffset = false;
  std::uint32_t dynamicIndex = 0;
};

struct OpenGLPipelineLayout {
  PipelineLayoutDesc desc;
  std::vector<DescriptorSetLayoutHandle> setLayouts;
  std::vector<OpenGLPipelineLayoutBinding> bindings;
  std::optional<PushConstantRangeDesc> pushConstants;
  std::uint32_t pushConstantGlBinding = 0;
};

struct OpenGLPipelineBinding {
  std::uint32_t set = 0;
  std::uint32_t binding = 0;
  DescriptorType type = DescriptorType::UniformBuffer;
  std::uint32_t glBinding = 0;
  bool dynamicOffset = false;
  std::uint32_t dynamicIndex = 0;
  GLuint blockIndex = GL_INVALID_INDEX;
  GLint location = -1;
};

struct OpenGLPipeline {
  GLuint program = 0;
  GLuint vao = 0;
  PipelineLayoutHandle layout;
  std::vector<DescriptorSetLayoutHandle> setLayouts;
  std::vector<OpenGLPipelineBinding> bindings;
  bool hasPushConstants = false;
  GLuint pushConstantBlockIndex = GL_INVALID_INDEX;
  std::uint32_t pushConstantGlBinding = 0;
  VertexLayout vertexLayout;
  PrimitiveTopology topology = PrimitiveTopology::Triangles;
  BlendMode blend = BlendMode::None;
  CullMode cull = CullMode::None;
  bool depthTest = false;
  bool depthWrite = false;
};

struct OpenGLRenderTarget {
  bool valid = false;
  bool backBuffer = false;
  GLuint fbo = 0;
  GLuint depthRenderbuffer = 0;
  TextureHandle colorTexture;
  TextureHandle depthTexture;
  int width = 0;
  int height = 0;
  bool hasColor = true;
  bool hasDepth = false;
};

struct OpenGLSwapChain {
  GLFWwindow *window = nullptr;
  RenderTargetHandle backBufferTarget;
};

class OpenGLDevice final : public RenderDevice {
private:
  ResourceTable<OpenGLBuffer, BufferTag> buffers;
  ResourceTable<OpenGLTexture, TextureTag> textures;
  ResourceTable<OpenGLSampler, SamplerTag> samplers;
  ResourceTable<OpenGLShader, ShaderTag> shaders;
  ResourceTable<OpenGLPipelineLayout, PipelineLayoutTag> pipelineLayouts;
  ResourceTable<OpenGLDescriptorSetLayout, DescriptorSetLayoutTag>
      descriptorSetLayouts;
  ResourceTable<OpenGLDescriptorSet, DescriptorSetTag> descriptorSets;
  ResourceTable<OpenGLPipeline, PipelineTag> pipelines;
  ResourceTable<OpenGLRenderTarget, RenderTargetTag> renderTargets;
  ResourceTable<OpenGLSwapChain, SwapChainTag> swapChains;
  ResourceTable<GLsync, FenceTag> fences;

  RenderDeviceCaps caps;
  GLint auxTextureUnit = 0;
  GLuint scratchVao = 0;

  bool createShaderProgram(OpenGLShader &shader, const ShaderDesc &desc);

public:
  OpenGLDevice() = default;
  ~OpenGLDevice() override;

  bool initialize(const DeviceDesc &desc);

  Backend getBackend() const override { return Backend::OpenGL; }
  const RenderDeviceCaps &getCaps() const override { return this->caps; }

  BufferHandle createBuffer(const BufferDesc &desc,
                            const void *data = nullptr) override;
  void destroyBuffer(BufferHandle handle) override;

  TextureHandle createTexture(const TextureDesc &desc,
                              const void *pixels = nullptr) override;
  void destroyTexture(TextureHandle handle) override;

  SamplerHandle createSampler(const SamplerDesc &desc) override;
  void destroySampler(SamplerHandle handle) override;

  DescriptorSetLayoutHandle
  createDescriptorSetLayout(const DescriptorSetLayoutDesc &desc) override;
  void
  destroyDescriptorSetLayout(DescriptorSetLayoutHandle handle) override;

  DescriptorSetHandle
  createDescriptorSet(const DescriptorSetDesc &desc) override;
  void destroyDescriptorSet(DescriptorSetHandle handle) override;

  ShaderHandle createShader(const ShaderDesc &desc) override;
  void destroyShader(ShaderHandle handle) override;

  std::shared_ptr<const ShaderReflection>
  getShaderReflection(ShaderHandle handle) const override;

  PipelineLayoutHandle
  createPipelineLayout(const PipelineLayoutDesc &desc) override;
  void destroyPipelineLayout(PipelineLayoutHandle handle) override;

  PipelineHandle createPipeline(const PipelineDesc &desc) override;
  void destroyPipeline(PipelineHandle handle) override;

  RenderTargetHandle createRenderTarget(const RenderTargetDesc &desc) override;
  void destroyRenderTarget(RenderTargetHandle handle) override;

  TextureHandle
  getRenderTargetColorTexture(RenderTargetHandle handle) const override;
  TextureHandle
  getRenderTargetDepthTexture(RenderTargetHandle handle) const override;
  int getRenderTargetWidth(RenderTargetHandle handle) const override;
  int getRenderTargetHeight(RenderTargetHandle handle) const override;

  std::unique_ptr<CommandList> createCommandList() override;

  FrameResult acquireNextImage(SwapChainHandle handle,
                               std::uint32_t &imageIndex) override;
  RenderTargetHandle
  getSwapChainRenderTarget(SwapChainHandle handle,
                           std::uint32_t imageIndex) const override;
  FrameResult submit(const SubmitInfo &info) override;
  void resizeSwapChain(SwapChainHandle handle, std::uint32_t width,
                       std::uint32_t height) override;
  void waitIdle() override;

  FenceHandle createFence() override;
  void destroyFence(FenceHandle fence) override;
  bool resetFence(FenceHandle fence) override;
  bool waitFence(FenceHandle fence,
                 std::uint64_t timeoutNanoseconds) override;
  bool isFenceSignaled(FenceHandle fence) override;

  SwapChainHandle createSwapChain(const SwapChainDesc &desc) override;
  void destroySwapChain(SwapChainHandle handle) override;

  OpenGLBuffer *findBuffer(BufferHandle handle);
  OpenGLTexture *findTexture(TextureHandle handle);
  OpenGLSampler *findSampler(SamplerHandle handle);
  OpenGLShader *findShader(ShaderHandle handle);
  OpenGLPipeline *findPipeline(PipelineHandle handle);
  OpenGLPipelineLayout *findPipelineLayout(PipelineLayoutHandle handle);
  OpenGLDescriptorSetLayout *findDescriptorSetLayout(DescriptorSetLayoutHandle handle);
  OpenGLDescriptorSet *findDescriptorSet(DescriptorSetHandle handle);
  OpenGLRenderTarget *findRenderTarget(RenderTargetHandle handle);
  OpenGLSwapChain *findSwapChain(SwapChainHandle handle);
  GLsync findFence(FenceHandle handle) const;

  GLuint getScratchVao() const { return this->scratchVao; }
  GLint getAuxTextureUnit() const { return this->auxTextureUnit; }
};

} // namespace celeste::rhi::opengl
