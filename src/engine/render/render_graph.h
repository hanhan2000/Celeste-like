#pragma once

#include "engine/render/render_frame.h"
#include "engine/render/render_target.h"
#include "engine/render/render_target_pool.h"
#include "engine/rhi/types.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace celeste::rhi {
class CommandList;
class RenderDevice;
}

namespace celeste::render {

class RenderPassContext;
class RenderPass;
class DescriptorSetArena;

class RenderGraph {
public:
  static constexpr std::uint32_t INVALID_INDEX = ~std::uint32_t{0};

  struct TextureHandle {
    std::uint32_t index = INVALID_INDEX;

    explicit operator bool() const { return this->index != INVALID_INDEX; }
    bool operator==(const TextureHandle &) const = default;
  };

  struct TextureDesc {
    int width = 0;
    int height = 0;
    RenderTargetFormat format = RenderTargetFormat::RGBA8;
    bool color = true;
    bool depth = false;
    bool depthSampled = false;
    bool linear = true;
  };

  class PassBuilder {
  private:
    friend class RenderGraph;

    RenderGraph *graph = nullptr;
    std::uint32_t pass = INVALID_INDEX;

    PassBuilder(RenderGraph &graph, std::uint32_t pass)
        : graph(&graph), pass(pass) {}

  public:
    PassBuilder(const PassBuilder &) = default;
    PassBuilder &operator=(const PassBuilder &) = default;

    PassBuilder &read(TextureHandle texture,
                      rhi::ResourceState state = rhi::ResourceState::ShaderRead);
    PassBuilder &write(
        TextureHandle texture,
        rhi::ResourceState state = rhi::ResourceState::RenderTarget);
  };

private:
  friend class RenderPassContext;

  struct Use {
    TextureHandle texture;
    rhi::ResourceState state = rhi::ResourceState::Undefined;
    bool write = false;
  };

  struct Pass {
    std::string name;
    std::vector<Use> uses;
    std::vector<std::uint32_t> dependencies;
    std::unique_ptr<RenderPass> renderPass;
    bool culled = false;
  };

  struct Resource {
    TextureDesc desc;
    RenderTargetRef importedTarget;
    bool imported = false;

    std::vector<std::uint32_t> readers;
    std::vector<std::uint32_t> writers;

    std::uint32_t firstPass = INVALID_INDEX;
    std::uint32_t lastPass = INVALID_INDEX;
    std::uint32_t physical = INVALID_INDEX;
  };

  struct Physical {
    TextureDesc desc;
    RenderTargetRef target;
    RenderTarget *owned = nullptr;
    bool imported = false;
    rhi::ResourceState state = rhi::ResourceState::Undefined;
    std::uint32_t lastUse = INVALID_INDEX;
  };

  rhi::RenderDevice *device = nullptr;
  RenderTargetPool *pool = nullptr;
  DescriptorSetArena *descriptorSets = nullptr;

  std::vector<Resource> resources;
  std::vector<Pass> passes;
  std::vector<Physical> physicals;
  std::vector<std::uint32_t> executionOrder;
  RenderTargetRef emptyTarget;

  std::uint64_t frameSerial = 0;
  bool compiled = false;

  void buildDependencies();
  void cullUnusedPasses();
  void sortPasses();
  void computeLifetimes();
  void allocateTransientTargets();

  void transition(std::uint32_t physical, rhi::ResourceState state,
                  rhi::CommandList &commandList);
  RenderTargetRef &resolve(TextureHandle handle);

public:
  RenderGraph() = default;
  ~RenderGraph();

  RenderGraph(const RenderGraph &) = delete;
  RenderGraph &operator=(const RenderGraph &) = delete;

  void beginFrame(rhi::RenderDevice &device, RenderTargetPool &pool,
                  std::uint64_t frameSerial,
                  DescriptorSetArena *descriptorSets = nullptr);

  TextureHandle importTexture(const RenderTargetRef &target,
                              const TextureDesc &desc);
  TextureHandle createTexture(const TextureDesc &desc);

  void addPass(std::string_view name,
               std::unique_ptr<RenderPass> renderPass);

  void compile();
  void execute(rhi::CommandList &commandList,
               const RenderFramePacket &framePacket);
  void endFrame();
};

class RenderPassContext {
private:
  friend class RenderGraph;

  rhi::CommandList *commandList = nullptr;
  RenderGraph *graph = nullptr;
  const RenderFramePacket *framePacket = nullptr;
  DescriptorSetArena *descriptorSets = nullptr;

  RenderPassContext(rhi::CommandList &commandList, RenderGraph &graph,
                    const RenderFramePacket &framePacket,
                    DescriptorSetArena *descriptorSets)
      : commandList(&commandList),
        graph(&graph),
        framePacket(&framePacket),
        descriptorSets(descriptorSets) {}

public:
  rhi::CommandList &getCommandList() const { return *this->commandList; }
  const RenderFramePacket &getFramePacket() const { return *this->framePacket; }
  DescriptorSetArena &getDescriptorSets() const {
    return *this->descriptorSets;
  }
  RenderTargetRef &getTarget(RenderGraph::TextureHandle handle) const;
};

class RenderPass {
public:
  virtual ~RenderPass() = default;

  // 在 declare 中声明本 pass 的 read/write；pass 对象由 RenderGraph 持有。
  virtual void declare(RenderGraph::PassBuilder &builder) = 0;
  virtual void execute(RenderPassContext &context) = 0;
};

} // namespace celeste::render
