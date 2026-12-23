#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/reflection.h"
#include "engine/rhi/types.h"

#include <cstdint>
#include <memory>
#include <span>

namespace celeste::rhi {

enum class FrameResult {
  Success,
  Suboptimal,
  OutOfDate,
  Error,
};

struct DeviceDesc {
  Backend backend = Backend::OpenGL;
  void *nativeWindow = nullptr;
};

struct SubmitInfo {
  std::span<CommandList *const> commandLists;
  FenceHandle fence;
  SwapChainHandle presentSwapChain;
};

struct RenderDeviceCaps {
  std::uint32_t maxPushConstantSize = 128;
  std::uint64_t minUniformBufferOffsetAlignment = 256;
  std::uint32_t maxUniformBufferBindings = 0;
  std::uint32_t maxTextureUnits = 0;
  std::uint32_t maxTextureSize = 0;
};

class RenderDevice {
public:
  virtual ~RenderDevice() = default;

  virtual Backend getBackend() const = 0;
  virtual const RenderDeviceCaps &getCaps() const = 0;

  virtual BufferHandle createBuffer(const BufferDesc &desc,
                                    const void *data = nullptr) = 0;
  virtual void destroyBuffer(BufferHandle handle) = 0;

  virtual TextureHandle createTexture(const TextureDesc &desc,
                                      const void *pixels = nullptr) = 0;
  virtual void destroyTexture(TextureHandle handle) = 0;

  virtual SamplerHandle createSampler(const SamplerDesc &desc) = 0;
  virtual void destroySampler(SamplerHandle handle) = 0;

  virtual DescriptorSetLayoutHandle
  createDescriptorSetLayout(const DescriptorSetLayoutDesc &desc) = 0;
  virtual void
  destroyDescriptorSetLayout(DescriptorSetLayoutHandle handle) = 0;

  virtual DescriptorSetHandle
  createDescriptorSet(const DescriptorSetDesc &desc) = 0;
  virtual void destroyDescriptorSet(DescriptorSetHandle handle) = 0;

  virtual ShaderHandle createShader(const ShaderDesc &desc) = 0;
  virtual void destroyShader(ShaderHandle handle) = 0;

  virtual std::shared_ptr<const ShaderReflection>
  getShaderReflection(ShaderHandle handle) const = 0;

  virtual PipelineLayoutHandle
  createPipelineLayout(const PipelineLayoutDesc &desc) = 0;
  virtual void destroyPipelineLayout(PipelineLayoutHandle handle) = 0;

  virtual PipelineHandle createPipeline(const PipelineDesc &desc) = 0;
  virtual void destroyPipeline(PipelineHandle handle) = 0;

  virtual RenderTargetHandle
  createRenderTarget(const RenderTargetDesc &desc) = 0;
  virtual void destroyRenderTarget(RenderTargetHandle handle) = 0;

  virtual TextureHandle
  getRenderTargetColorTexture(RenderTargetHandle handle) const = 0;
  virtual TextureHandle
  getRenderTargetDepthTexture(RenderTargetHandle handle) const = 0;
  virtual int getRenderTargetWidth(RenderTargetHandle handle) const = 0;
  virtual int getRenderTargetHeight(RenderTargetHandle handle) const = 0;

  virtual std::unique_ptr<CommandList> createCommandList() = 0;

  virtual FrameResult acquireNextImage(SwapChainHandle handle,
                                       std::uint32_t &imageIndex) = 0;
  virtual RenderTargetHandle
  getSwapChainRenderTarget(SwapChainHandle handle,
                           std::uint32_t imageIndex) const = 0;

  virtual FrameResult submit(const SubmitInfo &info) = 0;

  virtual void resizeSwapChain(SwapChainHandle handle, std::uint32_t width,
                               std::uint32_t height) = 0;

  virtual void waitIdle() = 0;

  virtual FenceHandle createFence() = 0;
  virtual void destroyFence(FenceHandle fence) = 0;
  virtual bool resetFence(FenceHandle fence) = 0;
  virtual bool waitFence(FenceHandle fence,
                         std::uint64_t timeoutNanoseconds) = 0;
  virtual bool isFenceSignaled(FenceHandle fence) = 0;

  virtual SwapChainHandle createSwapChain(const SwapChainDesc &desc) = 0;
  virtual void destroySwapChain(SwapChainHandle handle) = 0;
};

std::unique_ptr<RenderDevice> createRenderDevice(const DeviceDesc &desc);

} // namespace celeste::rhi
