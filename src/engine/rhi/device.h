#pragma once

#include "engine/rhi/command_list.h"
#include "engine/rhi/reflection.h"
#include "engine/rhi/types.h"

#include <memory>

namespace celeste::rhi {

class RenderDevice {
public:
  virtual ~RenderDevice() = default;

  virtual BufferHandle createBuffer(const BufferDesc &desc,
                                    const void *data = nullptr) = 0;
  virtual void destroyBuffer(BufferHandle handle) = 0;

  virtual TextureHandle createTexture(const TextureDesc &desc,
                                      const void *pixels = nullptr) = 0;
  virtual void destroyTexture(TextureHandle handle) = 0;

  virtual SamplerHandle createSampler(const SamplerDesc &desc) = 0;
  virtual void destroySampler(SamplerHandle handle) = 0;

  virtual ShaderHandle createShader(const ShaderDesc &desc) = 0;
  virtual void destroyShader(ShaderHandle handle) = 0;
  virtual const ShaderReflection *
  getShaderReflection(ShaderHandle handle) const = 0;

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
  virtual void submit(CommandList &commandList) = 0;
  virtual void submit(CommandList &commandList, FenceHandle fence) = 0;

  virtual FenceHandle createFence() = 0;
  virtual void destroyFence(FenceHandle fence) = 0;
  virtual bool waitFence(FenceHandle fence,
                         uint64_t timeoutNanoseconds) = 0;
  virtual bool isFenceSignaled(FenceHandle fence) = 0;

  virtual SwapChainHandle createSwapChain(const SwapChainDesc &desc) = 0;
  virtual void destroySwapChain(SwapChainHandle handle) = 0;
  virtual RenderTargetHandle
  getSwapChainRenderTarget(SwapChainHandle handle) const = 0;
  virtual bool beginFrame(SwapChainHandle handle) = 0;
  virtual void resizeSwapChain(SwapChainHandle handle, int width,
                               int height) = 0;
  virtual void present(SwapChainHandle handle) = 0;
};

std::unique_ptr<RenderDevice> createRenderDevice(Backend backend,
                                                 bool vsync = true);

} // namespace celeste::rhi
