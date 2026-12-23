#include "game/render/lighting/lighting_feature.h"

#include "engine/math/vec.h"
#include "engine/render/blur_pass.h"
#include "engine/render/render_graph.h"
#include "engine/render/screen_pass.h"
#include "engine/render/view_renderer.h"
#include "game/render/lighting/lighting_data.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <utility>

namespace celeste::game {

using namespace celeste::render;

namespace {

constexpr float BLOOM_STRENGTH = 1.0f;

bool setLightParameters(ParameterSet &parameters, const math::Vec4 &rect,
                        const math::Vec4 &params, const math::Vec4 &color) {
  return parameters.set("uRect", rect) && parameters.set("uParams", params) &&
         parameters.set("uColor", color);
}

}

LightingFeature::LightingFeature() = default;

LightingFeature::~LightingFeature() { this->destroy(); }

bool LightingFeature::create(RenderFeatureInit &init) {
  this->destroy();
  this->blurPass = std::make_unique<render::BlurPass>();
  if (!this->blurPass->create(init)) {
    this->destroy();
    return false;
  }

  ScreenEffectDesc lightDesc;
  lightDesc.fragmentPath = "shaders/game/darkness_light.frag";
  lightDesc.blend = BlendMode::Additive;
  lightDesc.colorFormat = RenderTargetFormat::RGBA16F;
  if (!this->lightEffect.create(init, lightDesc)) {
    this->destroy();
    return false;
  }

  ScreenEffectDesc composeDesc;
  composeDesc.fragmentPath = "shaders/game/darkness_compose.frag";
  composeDesc.colorFormat = RenderTargetFormat::RGBA8;
  if (!this->composeEffect.create(init, composeDesc)) {
    this->destroy();
    return false;
  }

  ScreenEffectDesc bloomMaskDesc;
  bloomMaskDesc.fragmentPath = "shaders/game/bloom_mask.frag";
  bloomMaskDesc.textures = {{"uGradient", "textures/bloom_gradient.png"}};
  bloomMaskDesc.blend = BlendMode::Alpha;
  bloomMaskDesc.colorFormat = RenderTargetFormat::RGBA8;
  if (!this->bloomMaskEffect.create(init, bloomMaskDesc)) {
    this->destroy();
    return false;
  }

  ScreenEffectDesc bloomComposeDesc;
  bloomComposeDesc.fragmentPath = "shaders/game/bloom_compose.frag";
  bloomComposeDesc.colorFormat = RenderTargetFormat::RGBA8;
  if (!this->bloomComposeEffect.create(init, bloomComposeDesc)) {
    this->destroy();
    return false;
  }

  return true;
}

void LightingFeature::destroy() {
  if (this->blurPass != nullptr) {
    this->blurPass->destroy();
    this->blurPass.reset();
  }
  this->lightEffect.destroy();
  this->composeEffect.destroy();
  this->bloomMaskEffect.destroy();
  this->bloomComposeEffect.destroy();
}

void LightingFeature::addPasses(RenderFeatureContext &context) {
  if (context.layer == nullptr)
    return;

  const std::shared_ptr<const LightingData> data =
      std::dynamic_pointer_cast<const LightingData>(context.layer->data);
  if (data == nullptr ||
      (data->darkness <= 0.0f && data->lights.empty() && data->blooms.empty()))
    return;

  RenderViewContext &render = context.render;
  if (render.width <= 0 || render.height <= 0)
    return;

  RenderGraph &graph = render.graph;
  const RenderGraph::TextureHandle lightMap =
      graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA16F,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = true,
      });

  const float targetWidth = static_cast<float>(render.width);
  const float targetHeight = static_cast<float>(render.height);
  const float scaleX =
      1.0f / std::max(render.raster.pixelSize.getX(), 0.000001f);
  const float scaleY =
      1.0f / std::max(render.raster.pixelSize.getY(), 0.000001f);

  ScreenPassDesc lightPass;
  lightPass.target = lightMap;
  lightPass.clear = true;
  for (const LightSource &light : data->lights) {
    if (light.intensity <= 0.0f || light.color.a <= 0.0f ||
        light.endRadius <= 0.0f)
      continue;

    const float centerX =
        (light.position.getX() - render.raster.rasterView.position.getX()) *
        scaleX;
    const float centerY =
        (light.position.getY() - render.raster.rasterView.position.getY()) *
        scaleY;

    const math::Vec4 rect{
        centerX / targetWidth * 2.0f - 1.0f,
        1.0f - centerY / targetHeight * 2.0f,
        light.endRadius * scaleX / targetWidth * 2.0f,
        light.endRadius * scaleY / targetHeight * 2.0f};
    const math::Vec4 params{light.startRadius, light.endRadius, light.intensity,
                            0.0f};
    const math::Vec4 color{light.color.r, light.color.g, light.color.b,
                           light.color.a};

    ParameterSet parameters = this->lightEffect.createParameters();
    if (!setLightParameters(parameters, rect, params, color)) {
      std::fprintf(stderr, "LightingFeature: 光源参数设置失败\n");
      continue;
    }

    ScreenPassDraw draw;
    draw.parameters = std::move(parameters);
    lightPass.draws.push_back(std::move(draw));
  }
  graph.addPass("LightMap",
                createScreenPass(this->lightEffect, std::move(lightPass)));

  const RenderGraph::TextureHandle target =
      graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA8,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = render.linearOutput,
      });

  const bool hasBlooms = !data->blooms.empty();
  const RenderGraph::TextureHandle composed =
      hasBlooms ? graph.createTexture(RenderGraph::TextureDesc{
                      .width = render.width,
                      .height = render.height,
                      .format = RenderTargetFormat::RGBA8,
                      .color = true,
                      .depth = false,
                      .depthSampled = false,
                      .linear = true,
                  })
                : target;

  ScreenPassDesc composePass;
  composePass.target = composed;
  composePass.textures = {{"uScene", context.color}, {"uLight", lightMap}};
  ParameterSet composeParameters = this->composeEffect.createParameters();
  if (!composeParameters.set("uParams",
                             math::Vec4{data->darkness, 0.0f, 0.0f, 0.0f})) {
    std::fprintf(stderr, "LightingFeature: 合成参数设置失败\n");
    return;
  }
  ScreenPassDraw composeDraw;
  composeDraw.parameters = std::move(composeParameters);
  composePass.draws.push_back(std::move(composeDraw));
  graph.addPass(
      "LightingCompose",
      createScreenPass(this->composeEffect, std::move(composePass)));

  if (!hasBlooms) {
    context.color = target;
    return;
  }

  const RenderGraph::TextureHandle blurHorizontal =
      graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA16F,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = true,
      });
  const RenderGraph::TextureHandle blurred =
      graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA16F,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = true,
      });
  graph.addPass("BloomBlurH",
                createBlurPass(*this->blurPass, composed, blurHorizontal, true));
  graph.addPass("BloomBlurV",
                createBlurPass(*this->blurPass, blurHorizontal, blurred, false));

  const RenderGraph::TextureHandle mask =
      graph.createTexture(RenderGraph::TextureDesc{
          .width = render.width,
          .height = render.height,
          .format = RenderTargetFormat::RGBA8,
          .color = true,
          .depth = false,
          .depthSampled = false,
          .linear = true,
      });
  ScreenPassDesc maskPass;
  maskPass.target = mask;
  maskPass.clear = true;
  for (const BloomSource &bloom : data->blooms) {
    if (bloom.alpha <= 0.0f || bloom.radius <= 0.0f)
      continue;

    const float centerX =
        (bloom.position.getX() - render.raster.rasterView.position.getX()) *
        scaleX;
    const float centerY =
        (bloom.position.getY() - render.raster.rasterView.position.getY()) *
        scaleY;

    const math::Vec4 rect{
        centerX / targetWidth * 2.0f - 1.0f,
        1.0f - centerY / targetHeight * 2.0f,
        bloom.radius * scaleX / targetWidth * 2.0f,
        bloom.radius * scaleY / targetHeight * 2.0f};
    const math::Vec4 params{bloom.alpha, 0.0f, 0.0f, 0.0f};

    ParameterSet parameters = this->bloomMaskEffect.createParameters();
    if (!parameters.set("uRect", rect) ||
        !parameters.set("uParams", params)) {
      std::fprintf(stderr, "LightingFeature: 泛光遮罩参数设置失败\n");
      continue;
    }
    if (parameters.getLayout() != nullptr &&
        parameters.getLayout()->find("uColor") != nullptr &&
        !parameters.set("uColor", math::Vec4{1.0f, 1.0f, 1.0f, 1.0f})) {
      std::fprintf(stderr, "LightingFeature: 泛光遮罩颜色参数设置失败\n");
      continue;
    }

    ScreenPassDraw draw;
    draw.parameters = std::move(parameters);
    maskPass.draws.push_back(std::move(draw));
  }
  graph.addPass("BloomMask",
                createScreenPass(this->bloomMaskEffect, std::move(maskPass)));

  ScreenPassDesc bloomComposePass;
  bloomComposePass.target = target;
  bloomComposePass.textures = {
      {"uScene", composed}, {"uBlurred", blurred}, {"uMask", mask}};
  ParameterSet bloomComposeParameters =
      this->bloomComposeEffect.createParameters();
  if (!bloomComposeParameters.set(
          "uParams", math::Vec4{BLOOM_STRENGTH, 0.0f, 0.0f, 0.0f})) {
    std::fprintf(stderr, "LightingFeature: 泛光合成参数设置失败\n");
    return;
  }
  ScreenPassDraw bloomComposeDraw;
  bloomComposeDraw.parameters = std::move(bloomComposeParameters);
  bloomComposePass.draws.push_back(std::move(bloomComposeDraw));
  graph.addPass(
      "BloomCompose",
      createScreenPass(this->bloomComposeEffect, std::move(bloomComposePass)));

  context.color = target;
}

} // namespace celeste::game
