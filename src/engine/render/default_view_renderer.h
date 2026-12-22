#pragma once

#include "engine/render/blur_pass.h"
#include "engine/render/composite_pass.h"
#include "engine/render/layer_composite_pass.h"
#include "engine/render/light2d_pass.h"
#include "engine/render/screen_distortion_pass.h"
#include "engine/render/view_renderer.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace celeste::render {

class DefaultViewRenderer final : public ViewRenderer {
private:
  struct FeatureEntry {
    RenderFeatureStage stage;
    std::unique_ptr<RenderFeature> feature;
  };

  ViewRendererDesc desc;
  CompositePass compositePass;
  BlurPass blurPass;
  ScreenDistortionPass screenDistortionPass;
  Light2DPass light2DPass;
  LayerCompositePass layerCompositePass;
  std::vector<FeatureEntry> features;

  void applyFeatures(RenderFeatureStage stage, RenderViewContext &context,
                     const ViewLayerPacket *layer, std::size_t layerIndex,
                     RenderGraph::TextureHandle &color,
                     const RenderResources &resources);

public:
  explicit DefaultViewRenderer(ViewRendererDesc desc = {});
  ~DefaultViewRenderer() override;

  bool create(ViewRendererInit &init) override;
  void destroy() override;

  RenderGraph::TextureHandle renderView(RenderViewContext &context) override;
};

}
