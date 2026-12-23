#pragma once

#include "engine/render/parameter.h"
#include "engine/render/screen_effect.h"
#include "engine/render/shader.h"
#include "engine/rhi/reflection.h"
#include "engine/rhi/types.h"

#include <memory>
#include <vector>

namespace celeste::render {

struct ScreenEffect::Impl {
  rhi::RenderDevice *device = nullptr;
  Shader shader;
  rhi::PipelineHandle pipeline{};
  rhi::BufferHandle quadBuffer{};
  std::vector<rhi::ShaderTextureBinding> textures;
  std::vector<rhi::TextureHandle> fixedTextures;
  std::vector<rhi::SamplerHandle> fixedSamplers;
  std::shared_ptr<const ParameterLayout> parameterLayout;

  void destroy();
};

} // namespace celeste::render
