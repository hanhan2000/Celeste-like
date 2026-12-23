#include "engine/render/screen_pass.h"

#include "engine/render/blur_pass.h"
#include "engine/render/descriptor_set_arena.h"
#include "engine/render/render_target.h"
#include "engine/render/screen_effect_internal.h"
#include "engine/rhi/command_list.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace celeste::render {

class ScreenRenderPass final : public RenderPass {
private:
  const ScreenEffect *effect = nullptr;
  RenderGraph::TextureHandle target;
  std::vector<ScreenPassTexture> textures;
  std::vector<ScreenPassDraw> draws;
  bool clear = false;
  bool valid = false;

  bool validate() const {
    if (this->effect == nullptr || this->effect->impl == nullptr ||
        !this->effect->impl->pipeline || !this->target) {
      std::fprintf(stderr, "ScreenPass: Effect 或目标无效\n");
      return false;
    }
    const ScreenEffect::Impl &impl = *this->effect->impl;
    if (impl.textures.size() != impl.fixedTextures.size() ||
        impl.textures.size() != impl.fixedSamplers.size()) {
      std::fprintf(stderr, "ScreenPass: Effect 纹理表不一致\n");
      return false;
    }

    for (const ScreenPassDraw &draw : this->draws) {
      if (draw.parameters.getLayout() != impl.parameterLayout.get()) {
        std::fprintf(stderr, "ScreenPass: 参数布局与 Effect 不一致\n");
        return false;
      }
      if (!draw.parameters.isComplete()) {
        std::fprintf(stderr, "ScreenPass: 存在未设置的 shader 参数\n");
        return false;
      }
    }

    for (std::size_t i = 0; i < impl.textures.size(); ++i) {
      const rhi::ShaderTextureBinding &texture = impl.textures[i];
      if (impl.fixedTextures[i])
        continue;

      const auto binding =
          std::find_if(this->textures.begin(), this->textures.end(),
                       [&texture](const ScreenPassTexture &candidate) {
                         return candidate.uniform == texture.name;
                       });
      if (binding == this->textures.end() || !binding->source) {
        std::fprintf(stderr, "ScreenPass: 缺少纹理绑定 %s\n",
                     texture.name.c_str());
        return false;
      }
    }

    for (const ScreenPassTexture &binding : this->textures) {
      if (!binding.source) {
        std::fprintf(stderr, "ScreenPass: 纹理绑定为空: %s\n",
                     binding.uniform.c_str());
        return false;
      }

      const auto found = std::find_if(
          impl.textures.begin(), impl.textures.end(),
          [&binding](const rhi::ShaderTextureBinding &texture) {
            return texture.name == binding.uniform;
          });
      if (found == impl.textures.end()) {
        std::fprintf(stderr, "ScreenPass: shader 中没有纹理 %s\n",
                     binding.uniform.c_str());
        return false;
      }
    }

    return true;
  }

public:
  ScreenRenderPass(const ScreenEffect &effect, ScreenPassDesc desc)
      : effect(&effect),
        target(desc.target),
        textures(std::move(desc.textures)),
        draws(std::move(desc.draws)),
        clear(desc.clear) {
    this->valid = this->validate();
  }

  void declare(RenderGraph::PassBuilder &builder) override {
    if (!this->valid)
      return;

    for (const ScreenPassTexture &texture : this->textures)
      builder.read(texture.source, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    if (!this->valid)
      return;
    if (this->draws.empty() && !this->clear)
      return;

    const ScreenEffect::Impl &impl = *this->effect->impl;
    const RenderTargetRef &renderTarget = context.getTarget(this->target);
    if (!renderTarget.handle)
      return;

    rhi::CommandList &commandList = context.getCommandList();
    rhi::RenderPassDesc passDesc;
    passDesc.target = renderTarget.handle;
    passDesc.colorLoad = this->clear ? rhi::LoadOp::Clear : rhi::LoadOp::Load;
    passDesc.colorStore = rhi::StoreOp::Store;
    passDesc.colorClear = rhi::ClearColor{0.0f, 0.0f, 0.0f, 0.0f};
    commandList.beginRenderPass(passDesc);
    commandList.bindPipeline(impl.pipeline);
    commandList.bindVertexBuffer(0, impl.quadBuffer);

    const rhi::DescriptorSetLayoutHandle setLayout =
        impl.shader.getDescriptorSetLayout(0);
    if (setLayout) {
      rhi::DescriptorSetDesc setDesc;
      setDesc.layout = setLayout;
      for (std::size_t i = 0; i < impl.textures.size(); ++i) {
        const rhi::ShaderTextureBinding &texture = impl.textures[i];
        rhi::TextureHandle textureHandle;
        rhi::SamplerHandle sampler;

        const auto binding =
            std::find_if(this->textures.begin(), this->textures.end(),
                         [&texture](const ScreenPassTexture &candidate) {
                           return candidate.uniform == texture.name;
                         });
        if (binding != this->textures.end()) {
          const RenderTargetRef &source = context.getTarget(binding->source);
          textureHandle = source.colorTexture;
          sampler = source.sampler;
        } else if (impl.fixedTextures[i]) {
          textureHandle = impl.fixedTextures[i];
          sampler = impl.fixedSamplers[i];
        }

        if (!textureHandle || !sampler)
          continue;

        std::uint32_t set = 0;
        std::uint32_t bindingIndex = 0;
        if (!impl.shader.findBinding(texture.name, set, bindingIndex) ||
            set != 0)
          continue;

        setDesc.entries.push_back(rhi::DescriptorSetEntry{
            bindingIndex,
            rhi::TextureSamplerBinding{textureHandle, sampler}});
      }

      const rhi::DescriptorSetHandle set =
          context.getDescriptorSets().create(setDesc);
      if (set)
        commandList.bindDescriptorSet(0, set);
    }

    for (const ScreenPassDraw &draw : this->draws) {
      if (draw.parameters.getSize() > 0) {
        commandList.pushConstants(
            rhi::ShaderStageMask::AllGraphics, 0,
            draw.parameters.getData(),
            draw.parameters.getSize());
      }
      commandList.draw(4);
    }

    commandList.endRenderPass();
  }
};

class BlurRenderPass final : public RenderPass {
private:
  const BlurPass *blurPass = nullptr;
  RenderGraph::TextureHandle source;
  RenderGraph::TextureHandle target;
  bool horizontal = true;

public:
  BlurRenderPass(const BlurPass &blurPass, RenderGraph::TextureHandle source,
                 RenderGraph::TextureHandle target, bool horizontal)
      : blurPass(&blurPass),
        source(source),
        target(target),
        horizontal(horizontal) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    if (!this->source || !this->target)
      return;

    builder.read(this->source, rhi::ResourceState::ShaderRead);
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    if (this->blurPass == nullptr || !this->source || !this->target)
      return;

    this->blurPass->record(context.getCommandList(),
                           context.getDescriptorSets(),
                           context.getTarget(this->source),
                           context.getTarget(this->target),
                           this->horizontal);
  }
};

std::unique_ptr<RenderPass> createScreenPass(const ScreenEffect &effect,
                                             ScreenPassDesc desc) {
  return std::make_unique<ScreenRenderPass>(effect, std::move(desc));
}

std::unique_ptr<RenderPass>
createBlurPass(const BlurPass &blurPass, RenderGraph::TextureHandle source,
               RenderGraph::TextureHandle target, bool horizontal) {
  return std::make_unique<BlurRenderPass>(blurPass, source, target, horizontal);
}

} // namespace celeste::render
