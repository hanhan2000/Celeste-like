#include "engine/render/render_graph.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"

#include <algorithm>
#include <cstdio>
#include <queue>
#include <utility>

namespace celeste::render {

RenderGraph::PassBuilder &
RenderGraph::PassBuilder::read(TextureHandle texture,
                               rhi::ResourceState state) {
  if (!texture)
    return *this;

  this->graph->passes[this->pass].uses.push_back(Use{texture, state, false});
  return *this;
}

RenderGraph::PassBuilder &
RenderGraph::PassBuilder::write(TextureHandle texture,
                                rhi::ResourceState state) {
  if (!texture)
    return *this;

  this->graph->passes[this->pass].uses.push_back(Use{texture, state, true});
  return *this;
}

RenderTargetRef &
RenderPassContext::getTarget(RenderGraph::TextureHandle handle) const {
  return this->graph->resolve(handle);
}

RenderGraph::~RenderGraph() = default;

void RenderGraph::beginFrame(rhi::RenderDevice &device, RenderTargetPool &pool,
                             std::uint64_t frameSerial,
                             DescriptorSetArena *descriptorSets) {
  this->device = &device;
  this->pool = &pool;
  this->descriptorSets = descriptorSets;
  this->frameSerial = frameSerial;
  this->resources.clear();
  this->passes.clear();
  this->physicals.clear();
  this->executionOrder.clear();
  this->compiled = false;
}

RenderGraph::TextureHandle
RenderGraph::importTexture(const RenderTargetRef &target,
                           const TextureDesc &desc) {
  Resource resource;
  resource.desc = desc;
  resource.imported = true;
  resource.importedTarget = target;

  const TextureHandle handle{
      static_cast<std::uint32_t>(this->resources.size())};
  this->resources.push_back(std::move(resource));
  return handle;
}

RenderGraph::TextureHandle
RenderGraph::createTexture(const TextureDesc &desc) {
  Resource resource;
  resource.desc = desc;
  resource.imported = false;

  const TextureHandle handle{
      static_cast<std::uint32_t>(this->resources.size())};
  this->resources.push_back(std::move(resource));
  return handle;
}

void RenderGraph::addPass(std::string_view name,
                          std::unique_ptr<RenderPass> renderPass) {
  if (renderPass == nullptr)
    return;

  const std::uint32_t index = static_cast<std::uint32_t>(this->passes.size());
  Pass pass;
  pass.name = std::string(name);
  pass.renderPass = std::move(renderPass);
  this->passes.push_back(std::move(pass));

  PassBuilder builder(*this, index);
  this->passes[index].renderPass->declare(builder);
}

void RenderGraph::buildDependencies() {
  for (Resource &resource : this->resources) {
    resource.readers.clear();
    resource.writers.clear();
  }

  for (std::uint32_t i = 0; i < this->passes.size(); ++i) {
    Pass &pass = this->passes[i];
    pass.dependencies.clear();

    for (const Use &use : pass.uses) {
      if (use.texture.index >= this->resources.size())
        continue;

      Resource &resource = this->resources[use.texture.index];

      if (use.write) {
        if (!resource.writers.empty())
          pass.dependencies.push_back(resource.writers.back());

        pass.dependencies.insert(pass.dependencies.end(),
                                 resource.readers.begin(),
                                 resource.readers.end());

        resource.writers.push_back(i);
        resource.readers.clear();
      } else {
        if (!resource.writers.empty())
          pass.dependencies.push_back(resource.writers.back());

        resource.readers.push_back(i);
      }
    }
  }
}

void RenderGraph::cullUnusedPasses() {
  const std::uint32_t passCount =
      static_cast<std::uint32_t>(this->passes.size());
  std::vector<bool> keep(passCount, false);
  std::vector<std::uint32_t> stack;

  // external output 的写入者是根。
  for (std::uint32_t i = 0; i < passCount; ++i) {
    for (const Use &use : this->passes[i].uses) {
      if (!use.write || use.texture.index >= this->resources.size())
        continue;
      if (!this->resources[use.texture.index].imported)
        continue;

      keep[i] = true;
      stack.push_back(i);
      break;
    }
  }

  // 没有 imported 输出的简单图保留全部 pass。
  if (stack.empty()) {
    for (std::uint32_t i = 0; i < passCount; ++i)
      keep[i] = true;
  }

  while (!stack.empty()) {
    const std::uint32_t current = stack.back();
    stack.pop_back();

    for (std::uint32_t dependency : this->passes[current].dependencies) {
      if (dependency >= passCount || keep[dependency])
        continue;
      keep[dependency] = true;
      stack.push_back(dependency);
    }
  }

  for (std::uint32_t i = 0; i < passCount; ++i)
    this->passes[i].culled = !keep[i];
}

void RenderGraph::sortPasses() {
  const std::uint32_t passCount =
      static_cast<std::uint32_t>(this->passes.size());
  std::vector<std::uint32_t> indegree(passCount, 0);
  std::vector<std::vector<std::uint32_t>> dependents(passCount);

  for (std::uint32_t i = 0; i < passCount; ++i) {
    if (this->passes[i].culled)
      continue;

    std::vector<std::uint32_t> dependencies = this->passes[i].dependencies;
    std::sort(dependencies.begin(), dependencies.end());
    dependencies.erase(std::unique(dependencies.begin(), dependencies.end()),
                       dependencies.end());

    for (std::uint32_t dependency : dependencies) {
      if (dependency >= passCount || this->passes[dependency].culled)
        continue;
      dependents[dependency].push_back(i);
      ++indegree[i];
    }
  }

  std::priority_queue<std::uint32_t, std::vector<std::uint32_t>,
                      std::greater<std::uint32_t>>
      ready;
  for (std::uint32_t i = 0; i < passCount; ++i) {
    if (!this->passes[i].culled && indegree[i] == 0)
      ready.push(i);
  }

  this->executionOrder.clear();
  while (!ready.empty()) {
    const std::uint32_t current = ready.top();
    ready.pop();
    this->executionOrder.push_back(current);

    for (std::uint32_t dependent : dependents[current]) {
      if (--indegree[dependent] == 0)
        ready.push(dependent);
    }
  }

  const std::size_t keptCount =
      static_cast<std::size_t>(std::count_if(
          this->passes.begin(), this->passes.end(),
          [](const Pass &pass) { return !pass.culled; }));
  if (this->executionOrder.size() == keptCount)
    return;

  std::fprintf(stderr, "RDG: pass 依赖存在环，剩余 pass 按声明顺序执行\n");
  for (std::uint32_t i = 0; i < passCount; ++i) {
    if (this->passes[i].culled)
      continue;
    if (std::find(this->executionOrder.begin(), this->executionOrder.end(),
                  i) == this->executionOrder.end())
      this->executionOrder.push_back(i);
  }
}

void RenderGraph::computeLifetimes() {
  const std::uint32_t resourceCount =
      static_cast<std::uint32_t>(this->resources.size());
  for (Resource &resource : this->resources) {
    resource.firstPass = INVALID_INDEX;
    resource.lastPass = INVALID_INDEX;
    resource.physical = INVALID_INDEX;
  }

  for (std::uint32_t order = 0; order < this->executionOrder.size(); ++order) {
    const Pass &pass = this->passes[this->executionOrder[order]];
    for (const Use &use : pass.uses) {
      if (use.texture.index >= resourceCount)
        continue;

      Resource &resource = this->resources[use.texture.index];
      resource.firstPass = std::min(resource.firstPass, order);
      resource.lastPass = std::max(resource.lastPass, order);
    }
  }
}

void RenderGraph::allocateTransientTargets() {
  this->physicals.clear();

  for (Resource &resource : this->resources) {
    if (resource.firstPass == INVALID_INDEX)
      continue;

    if (resource.imported) {
      const std::uint32_t index =
          static_cast<std::uint32_t>(this->physicals.size());
      Physical physical;
      physical.desc = resource.desc;
      physical.target = resource.importedTarget;
      physical.imported = true;
      physical.lastUse = resource.lastPass;
      this->physicals.push_back(physical);
      resource.physical = index;
      continue;
    }

    const std::uint32_t found = [&]() -> std::uint32_t {
      for (std::uint32_t i = 0; i < this->physicals.size(); ++i) {
        Physical &physical = this->physicals[i];
        if (physical.imported || physical.lastUse >= resource.firstPass)
          continue;
        const TextureDesc &a = physical.desc;
        const TextureDesc &b = resource.desc;
        if (a.width == b.width && a.height == b.height &&
            a.format == b.format && a.color == b.color &&
            a.depth == b.depth && a.depthSampled == b.depthSampled &&
            a.linear == b.linear)
          return i;
      }
      return INVALID_INDEX;
    }();

    if (found != INVALID_INDEX) {
      resource.physical = found;
      this->physicals[found].lastUse = resource.lastPass;
      continue;
    }

    RenderTargetConfig config;
    config.width = resource.desc.width;
    config.height = resource.desc.height;
    config.format = resource.desc.format;
    config.color = resource.desc.color;
    config.depth = resource.desc.depth;
    config.depthSampled = resource.desc.depthSampled;
    config.linear = resource.desc.linear;

    RenderTarget *target =
        this->pool != nullptr
            ? this->pool->acquire(config, this->frameSerial)
            : nullptr;
    if (target == nullptr) {
      std::fprintf(stderr, "RDG: 瞬态目标分配失败 %dx%d\n", config.width,
                   config.height);
      continue;
    }

    const std::uint32_t index =
        static_cast<std::uint32_t>(this->physicals.size());
    Physical physical;
    physical.desc = resource.desc;
    physical.target = target->getRef();
    physical.owned = target;
    physical.imported = false;
    physical.lastUse = resource.lastPass;
    this->physicals.push_back(physical);
    resource.physical = index;
  }
}

void RenderGraph::compile() {
  this->buildDependencies();
  this->cullUnusedPasses();
  this->sortPasses();
  this->computeLifetimes();
  this->allocateTransientTargets();
  this->compiled = true;
}

void RenderGraph::transition(std::uint32_t physicalIndex,
                             rhi::ResourceState state,
                             rhi::CommandList &commandList) {
  if (physicalIndex >= this->physicals.size())
    return;

  Physical &physical = this->physicals[physicalIndex];
  if (physical.state == state)
    return;

  if (physical.target.colorTexture)
    commandList.transitionTexture(physical.target.colorTexture,
                                  physical.state, state);
  if (physical.target.depthTexture)
    commandList.transitionTexture(physical.target.depthTexture,
                                  physical.state, state);
  physical.state = state;
}

RenderTargetRef &RenderGraph::resolve(TextureHandle handle) {
  if (handle.index >= this->resources.size())
    return this->emptyTarget;

  const Resource &resource = this->resources[handle.index];
  if (resource.physical >= this->physicals.size())
    return this->emptyTarget;

  return this->physicals[resource.physical].target;
}

void RenderGraph::execute(rhi::CommandList &commandList,
                          const RenderFramePacket &framePacket) {
  if (!this->compiled)
    return;

  for (std::uint32_t passIndex : this->executionOrder) {
    Pass &pass = this->passes[passIndex];

    for (const Use &use : pass.uses) {
      if (use.texture.index >= this->resources.size())
        continue;

      const Resource &resource = this->resources[use.texture.index];
      this->transition(resource.physical, use.state, commandList);
    }

    if (pass.renderPass != nullptr) {
      RenderPassContext context(commandList, *this, framePacket,
                                this->descriptorSets);
      pass.renderPass->execute(context);
    }
  }
}

void RenderGraph::endFrame() {
  for (const Physical &physical : this->physicals) {
    if (!physical.imported && physical.owned != nullptr && this->pool != nullptr)
      this->pool->release(physical.owned, this->frameSerial);
  }

  this->physicals.clear();
  this->compiled = false;
}

} // namespace celeste::render
