#include "engine/render/fullscreen_effect_runner.h"

#include "engine/render/descriptor_set_arena.h"
#include "engine/render/render_constants.h"
#include "engine/render/render_resource_manager.h"
#include "engine/render/shader.h"
#include "engine/render/view_renderer.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::render {

namespace {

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

struct EffectPassGpu {
  Shader shader;
  rhi::PipelineHandle pipeline;
  bool valid = false;
};

struct ResolvedTexture {
  enum class Kind {
    Previous,
    GraphColor,
    GraphDepth,
    External,
  };

  Kind kind = Kind::External;
  std::string uniform;
  RenderGraph::TextureHandle handle;
  rhi::TextureHandle texture;
  rhi::SamplerHandle sampler;
};

struct EffectPassPlan {
  const FullscreenEffectPassDesc *desc = nullptr;
  EffectPassGpu *gpu = nullptr;
  EffectPassGpu *copyGpu = nullptr;
  RenderTargetFormat format = RenderTargetFormat::RGBA8;
  int width = 0;
  int height = 0;
  bool lastPass = false;
  std::vector<ResolvedTexture> inputs;
  rhi::BufferHandle paramBuffer;
};

bool packEffectProperties(
    const FullscreenEffect &effect,
    const std::vector<EffectPropertyValue> &values,
    std::vector<unsigned char> &bytes) {
  bytes.clear();

  const auto &properties = effect.getProperties();
  if (values.size() != properties.size())
    return false;

  std::size_t offset = 0;

  const auto write = [&bytes, &offset](const void *source, std::size_t size,
                                       std::size_t alignment) {
    if (source == nullptr || size == 0)
      return false;

    offset = (offset + alignment - 1) / alignment * alignment;
    if (bytes.size() < offset + size)
      bytes.resize(offset + size, 0);
    std::memcpy(bytes.data() + offset, source, size);
    offset += size;
    return true;
  };

  for (std::size_t i = 0; i < properties.size(); ++i) {
    const EffectPropertyDesc &property = properties[i];
    const EffectPropertyValue &value = values[i];

    if (!effectValueMatchesType(property.type, value))
      return false;

    switch (property.type) {
    case EffectPropertyType::Texture2D:
      continue;
    case EffectPropertyType::Float: {
      if (!write(std::get_if<float>(&value), sizeof(float), 4))
        return false;
      break;
    }
    case EffectPropertyType::Int: {
      if (!write(std::get_if<std::int32_t>(&value), sizeof(std::int32_t), 4))
        return false;
      break;
    }
    case EffectPropertyType::Vec2: {
      const auto *v = std::get_if<math::Vec2>(&value);
      const float data[2] = {v->getX(), v->getY()};
      if (!write(data, sizeof(data), 8))
        return false;
      break;
    }
    case EffectPropertyType::Vec3: {
      const auto *v = std::get_if<math::Vec3>(&value);
      const float data[3] = {v->x, v->y, v->z};
      if (!write(data, sizeof(data), 16))
        return false;
      break;
    }
    case EffectPropertyType::Vec4: {
      const auto *v = std::get_if<math::Vec4>(&value);
      const float data[4] = {v->x, v->y, v->z, v->w};
      if (!write(data, sizeof(data), 16))
        return false;
      break;
    }
    case EffectPropertyType::Mat4: {
      const auto *v = std::get_if<math::Mat4>(&value);
      if (!write(v->m, sizeof(v->m), 16))
        return false;
      break;
    }
    }
  }

  if (offset > 0)
    bytes.resize((offset + 15) / 16 * 16, 0);
  return true;
}

bool resolveResourceInput(
    const std::string &name, const RenderResources &resources,
    ResolvedTexture &out) {
  if (name == "scene") {
    if (!resources.scene)
      return false;
    out.kind = ResolvedTexture::Kind::GraphColor;
    out.handle = resources.scene;
    return true;
  }
  if (name == "sceneDepth") {
    if (!resources.scene || !resources.sceneHasDepth)
      return false;
    out.kind = ResolvedTexture::Kind::GraphDepth;
    out.handle = resources.scene;
    return true;
  }
  if (name == "shadow") {
    if (!resources.shadow)
      return false;
    out.kind = ResolvedTexture::Kind::GraphDepth;
    out.handle = resources.shadow;
    return true;
  }
  if (name == "glow") {
    if (!resources.glow)
      return false;
    out.kind = ResolvedTexture::Kind::GraphColor;
    out.handle = resources.glow;
    return true;
  }
  if (name == "layerColor") {
    if (!resources.layerColor)
      return false;
    out.kind = ResolvedTexture::Kind::GraphColor;
    out.handle = resources.layerColor;
    return true;
  }
  if (name == "viewColor") {
    if (!resources.viewColor)
      return false;
    out.kind = ResolvedTexture::Kind::GraphColor;
    out.handle = resources.viewColor;
    return true;
  }
  return false;
}

}

class FullscreenEffectRenderPass final : public RenderPass {
private:
  EffectPassGpu *gpu = nullptr;
  EffectPassGpu *copyGpu = nullptr;
  rhi::BufferHandle quadBuffer;
  RenderGraph::TextureHandle copySource;
  RenderGraph::TextureHandle target;
  std::vector<ResolvedTexture> inputs;
  rhi::BufferHandle paramBuffer;
  std::vector<unsigned char> params;

public:
  FullscreenEffectRenderPass(EffectPassGpu &gpu,
                             EffectPassGpu *copyGpu,
                             rhi::BufferHandle quadBuffer,
                             RenderGraph::TextureHandle copySource,
                             RenderGraph::TextureHandle target,
                             std::vector<ResolvedTexture> inputs,
                             rhi::BufferHandle paramBuffer,
                             std::vector<unsigned char> params)
      : gpu(&gpu),
        copyGpu(copyGpu),
        quadBuffer(quadBuffer),
        copySource(copySource),
        target(target),
        inputs(std::move(inputs)),
        paramBuffer(paramBuffer),
        params(std::move(params)) {}

  void declare(RenderGraph::PassBuilder &builder) override {
    if (this->copyGpu != nullptr && this->copySource)
      builder.read(this->copySource, rhi::ResourceState::ShaderRead);
    for (const ResolvedTexture &input : this->inputs) {
      if (input.kind == ResolvedTexture::Kind::GraphColor ||
          input.kind == ResolvedTexture::Kind::GraphDepth)
        builder.read(input.handle, rhi::ResourceState::ShaderRead);
    }
    builder.write(this->target, rhi::ResourceState::RenderTarget);
  }

  void execute(RenderPassContext &context) override {
    if (this->gpu == nullptr || !this->gpu->valid || !this->gpu->pipeline ||
        !this->quadBuffer)
      return;

    const RenderTargetRef &target = context.getTarget(this->target);
    if (!target.handle)
      return;

    rhi::CommandList &commandList = context.getCommandList();
    DescriptorSetArena &descriptorSets = context.getDescriptorSets();
    rhi::RenderPassDesc passDesc;
    passDesc.target = target.handle;
    passDesc.colorLoad = rhi::LoadOp::Load;
    passDesc.colorStore = rhi::StoreOp::Store;
    commandList.beginRenderPass(passDesc);

    // 带混合的 pass 先把上一级颜色复制进目标，再在上一级颜色上混合。
    if (this->copyGpu != nullptr && this->copyGpu->valid &&
        this->copyGpu->pipeline && this->copySource) {
      const RenderTargetRef &source = context.getTarget(this->copySource);
      commandList.bindPipeline(this->copyGpu->pipeline);
      commandList.bindVertexBuffer(0, this->quadBuffer);

      rhi::DescriptorSetDesc copySetDesc;
      copySetDesc.layout = this->copyGpu->shader.getDescriptorSetLayout(0);
      std::uint32_t set = 0;
      std::uint32_t binding = 0;
      if (copySetDesc.layout &&
          this->copyGpu->shader.findBinding("uSource", set, binding) &&
          set == 0) {
        copySetDesc.entries.push_back(rhi::DescriptorSetEntry{
            binding, rhi::TextureSamplerBinding{source.colorTexture,
                                                source.sampler}});
      }
      const rhi::DescriptorSetHandle copySet =
          copySetDesc.layout ? descriptorSets.create(copySetDesc)
                             : rhi::DescriptorSetHandle{};
      if (copySet)
        commandList.bindDescriptorSet(0, copySet);
      commandList.draw(4);
    }

    commandList.bindPipeline(this->gpu->pipeline);
    commandList.bindVertexBuffer(0, this->quadBuffer);

    rhi::DescriptorSetDesc setDesc;
    setDesc.layout = this->gpu->shader.getDescriptorSetLayout(0);
    if (this->paramBuffer && !this->params.empty()) {
      std::uint32_t set = 0;
      std::uint32_t binding = 0;
      if (this->gpu->shader.findBinding("EffectParams", set, binding) &&
          set == 0) {
        setDesc.entries.push_back(rhi::DescriptorSetEntry{
            binding, rhi::BufferBinding{
                         this->paramBuffer, 0,
                         static_cast<std::uint64_t>(this->params.size())}});
      }
    }

    for (const ResolvedTexture &input : this->inputs) {
      rhi::TextureHandle texture;
      rhi::SamplerHandle sampler = input.sampler;
      if (input.kind == ResolvedTexture::Kind::GraphColor) {
        const RenderTargetRef &source = context.getTarget(input.handle);
        texture = source.colorTexture;
        sampler = source.sampler;
      } else if (input.kind == ResolvedTexture::Kind::GraphDepth) {
        const RenderTargetRef &source = context.getTarget(input.handle);
        texture = source.depthTexture;
        sampler = source.sampler;
      } else {
        texture = input.texture;
      }
      if (!texture || !sampler)
        continue;

      std::uint32_t set = 0;
      std::uint32_t binding = 0;
      if (!this->gpu->shader.findBinding(input.uniform, set, binding) ||
          set != 0)
        continue;
      setDesc.entries.push_back(rhi::DescriptorSetEntry{
          binding, rhi::TextureSamplerBinding{texture, sampler}});
    }

    if (this->paramBuffer && !this->params.empty())
      commandList.updateBuffer(this->paramBuffer, 0, this->params.data(),
                               this->params.size());

    if (setDesc.layout) {
      const rhi::DescriptorSetHandle set =
          setDesc.entries.empty() ? rhi::DescriptorSetHandle{}
                                  : descriptorSets.create(setDesc);
      if (set)
        commandList.bindDescriptorSet(0, set);
    }

    commandList.draw(4);
    commandList.endRenderPass();
  }
};

struct FullscreenEffectRunner::Impl {
  rhi::RenderDevice *device = nullptr;
  std::string assetRoot;
  rhi::BufferHandle quadBuffer;

  std::unordered_map<std::string, std::unique_ptr<EffectPassGpu>> passCache;
  std::array<std::vector<rhi::BufferHandle>, MAX_FRAMES_IN_FLIGHT> paramBuffers;
  std::array<std::vector<std::size_t>, MAX_FRAMES_IN_FLIGHT> paramSizes;
  std::size_t activeSlot = 0;
  std::size_t paramCursor = 0;

  EffectPassGpu *getPassGpu(const FullscreenEffectPassDesc &pass,
                            RenderTargetFormat format) {
    if (this->device == nullptr)
      return nullptr;

    std::string key =
        (pass.vertexPath.empty() ? "<builtin>\n" : pass.vertexPath + "\n") +
        pass.fragmentPath + "\n" +
        std::to_string(static_cast<int>(toRHITextureFormat(format))) + "\n" +
        std::to_string(static_cast<int>(pass.blend)) + "\n";
    for (const EffectInputDesc &input : pass.inputs) {
      key += input.uniform;
      key += "\n";
    }

    const auto found = this->passCache.find(key);
    if (found != this->passCache.end())
      return found->second->valid ? found->second.get() : nullptr;

    auto gpu = std::make_unique<EffectPassGpu>();
    const bool loaded =
        pass.vertexPath.empty()
            ? gpu->shader.loadFullscreenAuto(*this->device, pass.fragmentPath)
            : gpu->shader.loadAuto(*this->device, pass.vertexPath,
                                   pass.fragmentPath);
    if (!loaded) {
      std::fprintf(stderr, "FullscreenEffect: shader 加载失败: %s\n",
                   pass.fragmentPath.c_str());
      this->passCache.emplace(std::move(key), std::move(gpu));
      return nullptr;
    }

    rhi::PipelineDesc pipelineDesc;
    pipelineDesc.shader = gpu->shader.getHandle();
    pipelineDesc.layout = gpu->shader.getLayout();
    pipelineDesc.vertexLayout =
        rhi::VertexLayout{
            .bindings = {{0, sizeof(float) * 2,
                          rhi::VertexInputRate::PerVertex}},
            .attributes = {{0, 0, rhi::VertexFormat::Float2, 0}},
        };
    pipelineDesc.topology = rhi::PrimitiveTopology::TriangleStrip;
    pipelineDesc.blend = pass.blend;
    pipelineDesc.cull = rhi::CullMode::None;
    pipelineDesc.depthTest = false;
    pipelineDesc.depthWrite = false;
    pipelineDesc.target.hasColor = true;
    pipelineDesc.target.colorFormat = toRHITextureFormat(format);
    pipelineDesc.target.hasDepth = false;
    gpu->pipeline = this->device->createPipeline(pipelineDesc);
    gpu->valid = static_cast<bool>(gpu->pipeline);
    if (!gpu->valid)
      std::fprintf(stderr, "FullscreenEffect: pipeline 创建失败: %s\n",
                   pass.fragmentPath.c_str());

    EffectPassGpu *result = gpu->valid ? gpu.get() : nullptr;
    this->passCache.emplace(std::move(key), std::move(gpu));
    return result;
  }

  EffectPassGpu *getCopyGpu(RenderTargetFormat format) {
    FullscreenEffectPassDesc copyPass;
    copyPass.fragmentPath = this->assetRoot + "/shaders/post/copy.frag";
    copyPass.inputs.push_back(EffectInputDesc{
        .uniform = "uSource",
        .source = EffectInputSource::Previous,
        .name = {},
    });
    return this->getPassGpu(copyPass, format);
  }

  rhi::BufferHandle acquireParamBuffer(std::size_t size) {
    if (this->device == nullptr || size == 0)
      return {};

    const std::size_t index = this->paramCursor++;
    auto &buffers = this->paramBuffers[this->activeSlot];
    auto &sizes = this->paramSizes[this->activeSlot];

    if (index >= buffers.size()) {
      buffers.resize(index + 1);
      sizes.resize(index + 1, 0);
    }

    if (buffers[index] && sizes[index] >= size)
      return buffers[index];

    if (buffers[index]) {
      this->device->destroyBuffer(buffers[index]);
      buffers[index] = {};
    }

    rhi::BufferDesc desc;
    desc.size = size;
    desc.usage = rhi::BufferUsage::Uniform;
    desc.memory = rhi::MemoryAccess::HostVisible;
    buffers[index] = this->device->createBuffer(desc, nullptr);
    sizes[index] = buffers[index] ? size : 0;
    return buffers[index];
  }

  void destroy() {
    for (auto &entry : this->passCache) {
      if (entry.second == nullptr)
        continue;
      if (entry.second->pipeline && this->device != nullptr)
        this->device->destroyPipeline(entry.second->pipeline);
      entry.second->shader.destroy();
    }
    this->passCache.clear();

    for (auto &buffers : this->paramBuffers) {
      for (rhi::BufferHandle &buffer : buffers) {
        if (buffer && this->device != nullptr)
          this->device->destroyBuffer(buffer);
        buffer = {};
      }
    }
    for (auto &sizes : this->paramSizes)
      sizes.clear();

    if (this->quadBuffer && this->device != nullptr)
      this->device->destroyBuffer(this->quadBuffer);
    this->quadBuffer = {};
    this->device = nullptr;
    this->assetRoot.clear();
    this->activeSlot = 0;
    this->paramCursor = 0;
  }
};

FullscreenEffectRunner::FullscreenEffectRunner() : impl(std::make_unique<Impl>()) {}

FullscreenEffectRunner::~FullscreenEffectRunner() {
  this->destroy();
}

bool FullscreenEffectRunner::create(rhi::RenderDevice &device,
                                    const std::string &assetRoot) {
  this->destroy();

  this->impl->device = &device;
  this->impl->assetRoot = assetRoot;

  const float vertices[] = {
      -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
  };
  rhi::BufferDesc quadDesc;
  quadDesc.size = sizeof(vertices);
  quadDesc.usage = rhi::BufferUsage::Vertex;
  this->impl->quadBuffer = device.createBuffer(quadDesc, vertices);
  if (!this->impl->quadBuffer) {
    this->destroy();
    return false;
  }
  return true;
}

void FullscreenEffectRunner::destroy() {
  if (this->impl != nullptr)
    this->impl->destroy();
}

void FullscreenEffectRunner::beginFrame(std::uint32_t frameSlot) {
  if (this->impl == nullptr)
    return;

  this->impl->activeSlot = frameSlot % MAX_FRAMES_IN_FLIGHT;
  this->impl->paramCursor = 0;
}

RenderGraph::TextureHandle FullscreenEffectRunner::apply(
    RenderViewContext &view, RenderGraph::TextureHandle input,
    const std::vector<FullscreenEffectInstance> &effects,
    const RenderResources &resources) {
  if (!input || this->impl == nullptr || this->impl->device == nullptr)
    return input;

  RenderGraph::TextureHandle current = input;
  const RenderTargetFormat inputFormat = view.colorFormat;

  for (const FullscreenEffectInstance &instance : effects) {
    if (!instance.enabled || instance.effect == nullptr)
      continue;

    const FullscreenEffect &effect = *instance.effect;
    const auto &properties = effect.getProperties();
    std::vector<EffectPropertyValue> values = effect.getDefaultValues();
    if (values.size() != properties.size()) {
      std::fprintf(stderr, "FullscreenEffect: 默认属性数量不匹配\n");
      continue;
    }
    for (std::size_t i = 0;
         i < instance.values.size() && i < properties.size(); ++i)
      values[i] = instance.values[i];

    bool validValues = true;
    for (std::size_t i = 0; i < properties.size(); ++i) {
      if (!effectValueMatchesType(properties[i].type, values[i])) {
        std::fprintf(stderr, "FullscreenEffect: 属性类型错误: %s\n",
                     properties[i].name.c_str());
        validValues = false;
        break;
      }
    }
    if (!validValues)
      continue;

    std::vector<unsigned char> params;
    if (!packEffectProperties(effect, values, params)) {
      std::fprintf(stderr, "FullscreenEffect: 参数打包失败\n");
      continue;
    }

    std::vector<EffectPassPlan> plans;
    const auto &passes = effect.getPasses();
    bool validEffect = true;

    for (std::size_t passIndex = 0; passIndex < passes.size(); ++passIndex) {
      const FullscreenEffectPassDesc &pass = passes[passIndex];
      EffectPassPlan plan;
      plan.desc = &pass;
      plan.format = pass.format.value_or(inputFormat);
      if (plan.format == RenderTargetFormat::Depth24) {
        validEffect = false;
        break;
      }

      plan.width = static_cast<int>(
          std::lround(static_cast<float>(view.width) *
                      pass.resolutionScale));
      plan.height = static_cast<int>(
          std::lround(static_cast<float>(view.height) *
                      pass.resolutionScale));
      plan.width = std::max(1, plan.width);
      plan.height = std::max(1, plan.height);

      const bool lastPass = passIndex + 1 == passes.size();
      plan.lastPass = lastPass;
      if (lastPass &&
          (plan.format != inputFormat || plan.width != view.width ||
           plan.height != view.height)) {
        std::fprintf(stderr,
                     "FullscreenEffect: 最后一个 pass 必须与 View 目标一致\n");
        validEffect = false;
        break;
      }

      for (const EffectInputDesc &inputDesc : pass.inputs) {
        ResolvedTexture resolved;
        resolved.uniform = inputDesc.uniform;

        if (inputDesc.source == EffectInputSource::Previous) {
          resolved.kind = ResolvedTexture::Kind::Previous;
          plan.inputs.push_back(resolved);
          continue;
        }
        if (inputDesc.source == EffectInputSource::Resource) {
          if (!resolveResourceInput(inputDesc.name, resources, resolved)) {
            std::fprintf(stderr,
                         "FullscreenEffect: 资源输入无效: %s\n",
                         inputDesc.name.c_str());
            validEffect = false;
            break;
          }
          plan.inputs.push_back(resolved);
          continue;
        }

        const std::size_t propertyIndex =
            effect.findProperty(inputDesc.name);
        if (propertyIndex >= properties.size() ||
            properties[propertyIndex].type !=
                EffectPropertyType::Texture2D) {
          validEffect = false;
          break;
        }

        const auto *textureId =
            std::get_if<TextureResourceId>(&values[propertyIndex]);
        if (textureId == nullptr || !*textureId) {
          validEffect = false;
          break;
        }

        const GpuTexture *texture =
            view.resourceManager.getTexture(*textureId);
        if (texture == nullptr || !texture->valid ||
            !texture->texture) {
          validEffect = false;
          break;
        }

        resolved.kind = ResolvedTexture::Kind::External;
        resolved.texture = texture->texture;
        resolved.sampler = texture->sampler;
        plan.inputs.push_back(resolved);
      }

      if (!validEffect)
        break;

      plan.gpu = this->impl->getPassGpu(pass, plan.format);
      if (plan.gpu == nullptr) {
        validEffect = false;
        break;
      }

      if (pass.blend != rhi::BlendMode::None) {
        plan.copyGpu = this->impl->getCopyGpu(plan.format);
        if (plan.copyGpu == nullptr) {
          validEffect = false;
          break;
        }
      }

      if (!params.empty()) {
        plan.paramBuffer =
            this->impl->acquireParamBuffer(params.size());
        if (!plan.paramBuffer) {
          validEffect = false;
          break;
        }
      }
      plans.push_back(std::move(plan));
    }

    if (!validEffect || plans.size() != passes.size()) {
      if (!validEffect)
        std::fprintf(stderr, "FullscreenEffect: 跳过无效效果\n");
      continue;
    }

    for (EffectPassPlan &plan : plans) {
      const RenderGraph::TextureDesc targetDesc{
          .width = plan.width,
          .height = plan.height,
          .format = plan.format,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = plan.lastPass ? view.linearOutput : plan.desc->linear,
      };
      const RenderGraph::TextureHandle target =
          view.graph.createTexture(targetDesc);

      std::vector<ResolvedTexture> inputs = plan.inputs;
      for (ResolvedTexture &input : inputs) {
        if (input.kind != ResolvedTexture::Kind::Previous)
          continue;
        input.kind = ResolvedTexture::Kind::GraphColor;
        input.handle = current;
      }

      auto pass = std::make_unique<FullscreenEffectRenderPass>(
          *plan.gpu, plan.copyGpu, this->impl->quadBuffer, current, target,
          std::move(inputs), plan.paramBuffer, params);
      view.graph.addPass("FullscreenEffect", std::move(pass));
      current = target;
    }
  }

  return current;
}

}
