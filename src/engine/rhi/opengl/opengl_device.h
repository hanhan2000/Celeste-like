#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <glad/gl.h>
#include <vector>

struct GLFWwindow;

namespace celeste::rhi::opengl {

struct OpenGLBuffer {
  GLuint id = 0;
  GLenum target = 0;
  uint64_t size = 0;
};

struct OpenGLTexture {
  GLuint id = 0;
};

struct OpenGLSampler {
  GLuint id = 0;
};

struct OpenGLShader {
  GLuint program = 0;
  ShaderReflection reflection;
};

struct OpenGLPipeline {
  GLuint program = 0;
  GLuint vao = 0;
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

class OpenGLCommandList;

class OpenGLDevice final : public RenderDevice {
private:
  std::vector<OpenGLBuffer> buffers{OpenGLBuffer{}};
  std::vector<OpenGLTexture> textures{OpenGLTexture{}};
  std::vector<OpenGLSampler> samplers{OpenGLSampler{}};
  std::vector<OpenGLShader> shaders{OpenGLShader{}};
  std::vector<OpenGLPipeline> pipelines{OpenGLPipeline{}};
  std::vector<OpenGLRenderTarget> renderTargets{OpenGLRenderTarget{}};
  std::vector<OpenGLSwapChain> swapChains{OpenGLSwapChain{}};
  std::vector<GLsync> fences{nullptr};

  GLuint pushConstantBuffer = 0;
  GLuint scratchVao = 0;
  GLint auxTextureUnit = 0;

  bool configureBindings(GLuint program, const ShaderDesc &desc,
                         ShaderReflection &reflection);

public:
  OpenGLDevice() = default;
  ~OpenGLDevice() override;

  bool initialize(bool vsync);

  BufferHandle createBuffer(const BufferDesc &desc,
                            const void *data = nullptr) override;
  void destroyBuffer(BufferHandle handle) override;

  TextureHandle createTexture(const TextureDesc &desc,
                              const void *pixels = nullptr) override;
  void destroyTexture(TextureHandle handle) override;

  SamplerHandle createSampler(const SamplerDesc &desc) override;
  void destroySampler(SamplerHandle handle) override;

  ShaderHandle createShader(const ShaderDesc &desc) override;
  void destroyShader(ShaderHandle handle) override;
  const ShaderReflection *
  getShaderReflection(ShaderHandle handle) const override;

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
  void submit(CommandList &commandList) override;
  void submit(CommandList &commandList, FenceHandle fence) override;

  FenceHandle createFence() override;

  void destroyFence(FenceHandle fence) override;

  bool waitFence(FenceHandle fence, uint64_t timeoutNanoseconds) override;

  bool isFenceSignaled(FenceHandle fence) override;

  SwapChainHandle createSwapChain(const SwapChainDesc &desc) override;

  void destroySwapChain(SwapChainHandle handle) override;

  RenderTargetHandle
  getSwapChainRenderTarget(SwapChainHandle handle) const override;

  bool beginFrame(SwapChainHandle handle) override;

  void resizeSwapChain(SwapChainHandle handle, int width, int height) override;
  void present(SwapChainHandle handle) override;

  OpenGLBuffer *findBuffer(BufferHandle handle);

  OpenGLTexture *findTexture(TextureHandle handle);

  OpenGLSampler *findSampler(SamplerHandle handle);

  OpenGLPipeline *findPipeline(PipelineHandle handle);

  OpenGLRenderTarget *findRenderTarget(RenderTargetHandle handle);

  GLuint getPushConstantBuffer() const { return this->pushConstantBuffer; }

  GLuint getScratchVao() const { return this->scratchVao; }
};

} // namespace celeste::rhi::opengl
