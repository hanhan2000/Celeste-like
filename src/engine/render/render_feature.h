#pragma once

#include "engine/render/render_extension.h"
#include "engine/render/render_resources.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class RenderFeature;
struct RenderViewContext;
struct ViewLayerPacket;

enum class RenderFeatureStage {
  AfterScene,       // 每层原始场景完成，光照/合成之前
  AfterLighting,    // 每层光照/合成之后，内置层效果之前
  AfterLayer,       // 每层内置效果完成，LayerComposite 之前
  AfterView,        // 当前组所有层合成后，组全屏效果链之前
  AfterViewEffects, // 当前组全屏效果链之后
};

struct RenderFeatureInit {
  rhi::RenderDevice &device;
  const std::string &assetRoot;
};

struct RenderFeatureContext {
  RenderViewContext &render;
  const ViewLayerPacket *layer = nullptr;
  std::size_t layerIndex = 0;
  // 当前颜色链；修改它就等于把效果接入后续流程。
  RenderGraph::TextureHandle &color;
  // 当前阶段可用的引擎资源，只读。
  const RenderResources &resources;
};

class RenderFeature {
public:
  virtual ~RenderFeature() = default;

  virtual bool create(RenderFeatureInit &) { return true; }
  virtual void destroy() {}

  virtual void addPasses(RenderFeatureContext &context) = 0;
};

using RenderFeatureFactory =
    std::function<std::unique_ptr<RenderFeature>()>;

}
