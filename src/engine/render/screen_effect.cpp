#include "engine/render/screen_effect.h"

#include "engine/render/render_feature.h"
#include "engine/rhi/device.h"
#include "engine/rhi/reflection.h"
#include "engine/render/screen_effect_internal.h"

#include <cstdio>
#include <utility>

#include <stb_image.h>

namespace celeste::render {

namespace {

rhi::BlendMode toRHIBlendMode(BlendMode blend) {
  switch (blend) {
  case BlendMode::None:
    return rhi::BlendMode::None;
  case BlendMode::Alpha:
    return rhi::BlendMode::Alpha;
  case BlendMode::Additive:
    return rhi::BlendMode::Additive;
  case BlendMode::PremultipliedAlpha:
    return rhi::BlendMode::PremultipliedAlpha;
  }
  return rhi::BlendMode::None;
}

rhi::TextureFormat toRHITextureFormat(RenderTargetFormat format) {
  switch (format) {
  case RenderTargetFormat::RGBA8:
    return rhi::TextureFormat::RGBA8;
  case RenderTargetFormat::RGBA16F:
    return rhi::TextureFormat::RGBA16F;
  case RenderTargetFormat::Depth24:
    return rhi::TextureFormat::Depth24;
  }
  return rhi::TextureFormat::RGBA8;
}

}

void ScreenEffect::Impl::destroy() {
  if (this->device != nullptr) {
    if (this->pipeline)
      this->device->destroyPipeline(this->pipeline);
    if (this->quadBuffer)
      this->device->destroyBuffer(this->quadBuffer);
    for (rhi::TextureHandle texture : this->fixedTextures) {
      if (texture)
        this->device->destroyTexture(texture);
    }
    for (rhi::SamplerHandle sampler : this->fixedSamplers) {
      if (sampler)
        this->device->destroySampler(sampler);
    }
  }

  this->shader.destroy();
  this->textures.clear();
  this->fixedTextures.clear();
  this->fixedSamplers.clear();
  this->parameterLayout.reset();
  this->device = nullptr;
  this->pipeline = {};
  this->quadBuffer = {};
}

ScreenEffect::ScreenEffect() = default;

ScreenEffect::~ScreenEffect() { this->destroy(); }

bool ScreenEffect::create(RenderFeatureInit &init,
                          const ScreenEffectDesc &desc) {
  if (desc.fragmentPath.empty()) {
    std::fprintf(stderr, "ScreenEffect: 缺少 fragment shader\n");
    return false;
  }
  if (desc.colorFormat == RenderTargetFormat::Depth24) {
    std::fprintf(stderr, "ScreenEffect: 输出不能是深度格式\n");
    return false;
  }

  this->destroy();
  auto impl = std::make_unique<Impl>();
  impl->device = &init.device;

  if (!impl->shader.loadFullscreenAuto(
          init.device, init.assetRoot + "/" + desc.fragmentPath)) {
    impl->destroy();
    return false;
  }

  const std::shared_ptr<const rhi::ShaderReflection> reflection =
      impl->shader.getReflection();
  if (reflection == nullptr) {
    std::fprintf(stderr, "ScreenEffect: shader 反射为空\n");
    impl->destroy();
    return false;
  }

  impl->textures = reflection->textures;
  impl->fixedTextures.assign(impl->textures.size(), {});
  impl->fixedSamplers.assign(impl->textures.size(), {});

  for (const rhi::ShaderUniformBlock &block : reflection->uniformBlocks) {
    if (block.name != "PushConstants")
      continue;

    impl->parameterLayout = createParameterLayout(block);
    if (impl->parameterLayout == nullptr) {
      impl->destroy();
      return false;
    }
  }

  for (const ScreenTextureDesc &textureDesc : desc.textures) {
    std::size_t index = 0;
    for (; index < impl->textures.size(); ++index) {
      if (impl->textures[index].name == textureDesc.uniform)
        break;
    }
    if (index >= impl->textures.size()) {
      std::fprintf(stderr, "ScreenEffect: shader 中不存在纹理 %s\n",
                   textureDesc.uniform.c_str());
      impl->destroy();
      return false;
    }
    if (impl->fixedTextures[index]) {
      std::fprintf(stderr, "ScreenEffect: 固定纹理重复: %s\n",
                   textureDesc.uniform.c_str());
      impl->destroy();
      return false;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    const std::string path = init.assetRoot + "/" + textureDesc.path;
    unsigned char *pixels =
        stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (pixels == nullptr) {
      std::fprintf(stderr, "ScreenEffect: 固定纹理加载失败: %s\n",
                   path.c_str());
      impl->destroy();
      return false;
    }

    rhi::TextureDesc gpuTextureDesc;
    gpuTextureDesc.width = width;
    gpuTextureDesc.height = height;
    gpuTextureDesc.format = rhi::TextureFormat::RGBA8;
    gpuTextureDesc.usage = rhi::TextureUsage::Sampled;
    const rhi::TextureHandle texture =
        init.device.createTexture(gpuTextureDesc, pixels);
    stbi_image_free(pixels);
    if (!texture) {
      impl->destroy();
      return false;
    }

    rhi::SamplerDesc samplerDesc;
    samplerDesc.minFilter = rhi::Filter::Linear;
    samplerDesc.magFilter = rhi::Filter::Linear;
    samplerDesc.wrapU = rhi::WrapMode::ClampToEdge;
    samplerDesc.wrapV = rhi::WrapMode::ClampToEdge;
    const rhi::SamplerHandle sampler = init.device.createSampler(samplerDesc);
    if (!sampler) {
      init.device.destroyTexture(texture);
      impl->destroy();
      return false;
    }

    impl->fixedTextures[index] = texture;
    impl->fixedSamplers[index] = sampler;
  }

  rhi::PipelineDesc pipelineDesc;
  pipelineDesc.shader = impl->shader.getHandle();
  pipelineDesc.layout = impl->shader.getLayout();
  pipelineDesc.vertexLayout =
      rhi::VertexLayout{
          .bindings = {{0, sizeof(float) * 2,
                        rhi::VertexInputRate::PerVertex}},
          .attributes = {{0, 0, rhi::VertexFormat::Float2, 0}},
      };
  pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
  pipelineDesc.blend = toRHIBlendMode(desc.blend);
  pipelineDesc.cull = rhi::CullMode::None;
  pipelineDesc.depthTest = false;
  pipelineDesc.depthWrite = false;
  pipelineDesc.target.hasColor = true;
  pipelineDesc.target.colorFormat = toRHITextureFormat(desc.colorFormat);
  pipelineDesc.target.hasDepth = false;
  impl->pipeline = init.device.createPipeline(pipelineDesc);
  if (!impl->pipeline) {
    impl->destroy();
    return false;
  }

  const float quadVertices[] = {-1.0f, -1.0f, 1.0f, -1.0f,
                                -1.0f, 1.0f,  1.0f, 1.0f};
  rhi::BufferDesc quadDesc;
  quadDesc.size = sizeof(quadVertices);
  quadDesc.usage = rhi::BufferUsage::Vertex;
  impl->quadBuffer = init.device.createBuffer(quadDesc, quadVertices);
  if (!impl->quadBuffer) {
    impl->destroy();
    return false;
  }

  this->impl = std::move(impl);
  return true;
}

void ScreenEffect::destroy() {
  if (this->impl == nullptr)
    return;

  this->impl->destroy();
  this->impl.reset();
}

ParameterSet ScreenEffect::createParameters() const {
  if (this->impl == nullptr)
    return ParameterSet{};
  return ParameterSet(this->impl->parameterLayout);
}

} // namespace celeste::render
