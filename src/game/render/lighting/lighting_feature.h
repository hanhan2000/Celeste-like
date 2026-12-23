#pragma once

#include "engine/render/render_feature.h"
#include "engine/render/screen_effect.h"

#include <memory>

namespace celeste::render {
class BlurPass;
}

namespace celeste::game {

class LightingData;

class LightingFeature final : public render::RenderFeature {
private:
  std::unique_ptr<render::BlurPass> blurPass;
  render::ScreenEffect lightEffect;
  render::ScreenEffect composeEffect;
  render::ScreenEffect bloomMaskEffect;
  render::ScreenEffect bloomComposeEffect;

public:
  LightingFeature();
  ~LightingFeature() override;

  bool create(render::RenderFeatureInit &init) override;
  void destroy() override;

  void addPasses(render::RenderFeatureContext &context) override;
};

} // namespace celeste::game
