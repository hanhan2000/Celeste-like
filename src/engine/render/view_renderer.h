#pragma once

#include "engine/render/render_feature.h"
#include "engine/render/render_graph.h"
#include "engine/render/render_resources.h"
#include "engine/render/render_target.h"
#include "engine/render/view_raster.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

class FullscreenEffectRunner;
class Renderer2D;
class Renderer3D;
class RenderResourceManager;
class ViewRenderer;
struct RenderFramePacket;
struct RenderGroupPacket;
struct ViewPacket;
struct WorldPacket;

struct RenderViewContext {
  RenderGraph &graph;
  const RenderResourceManager &resourceManager;
  Renderer2D &renderer2D;
  Renderer3D &renderer3D;
  FullscreenEffectRunner &fullscreenEffects;
  const RenderFramePacket &frame;
  const ViewPacket &view;
  const RenderGroupPacket &group;
  const WorldPacket &world;
  std::size_t viewIndex = 0;
  std::size_t groupIndex = 0;
  int width = 0;
  int height = 0;
  ViewRaster raster;
  RenderTargetFormat colorFormat = RenderTargetFormat::RGBA8;
  bool linearOutput = false;
  std::uint64_t frameSerial = 0;
  std::uint32_t frameSlot = 0;
};

struct ViewRendererInit {
  rhi::RenderDevice &device;
  const std::string &assetRoot;
};

class ViewRenderer {
public:
  virtual ~ViewRenderer() = default;

  virtual bool create(ViewRendererInit &) { return true; }
  virtual void destroy() {}

  // 渲染一个 RenderGroup 到单个颜色目标。
  // 目标按预乘 alpha 保存，最终由输出合成阶段叠加到画面。
  virtual RenderGraph::TextureHandle
  renderView(RenderViewContext &context) = 0;
};

using ViewRendererFactory =
    std::function<std::unique_ptr<ViewRenderer>()>;

class ViewRendererRegistry {
private:
  std::unordered_map<std::uint32_t, std::unique_ptr<ViewRenderer>> renderers;
  std::unique_ptr<ViewRenderer> defaultRenderer;

public:
  ViewRendererRegistry() = default;
  ~ViewRendererRegistry();

  ViewRendererRegistry(const ViewRendererRegistry &) = delete;
  ViewRendererRegistry &operator=(const ViewRendererRegistry &) = delete;

  void setDefault(std::unique_ptr<ViewRenderer> renderer);
  bool add(ViewRendererId id, std::unique_ptr<ViewRenderer> renderer);
  ViewRenderer *find(ViewRendererId id) const;
  ViewRenderer *getDefault() const;
  void destroyAll();
};

struct ViewRendererFeatureDesc {
  RenderFeatureStage stage;
  RenderFeatureFactory factory;
};

struct ViewRendererDesc {
  std::vector<ViewRendererFeatureDesc> features;
};

}
