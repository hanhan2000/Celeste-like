#pragma once

#include "engine/render/color.h"
#include "engine/render/render_resource_id.h"
#include "engine/render/render_state.h"
#include "engine/rhi/types.h"

#include <string>
#include <vector>

namespace celeste::render {

struct TextureUpload {
  int width = 0;
  int height = 0;
  rhi::TextureFormat format = rhi::TextureFormat::RGBA8;
  std::vector<unsigned char> pixels;
};

struct MaterialResourceDesc {
  std::string vertexShaderPath;
  std::string fragmentShaderPath;
  Color baseColor{Color::WHITE};
  TextureResourceId baseColorTexture;
  bool flipTextureV = false;
  bool textureSRGB = false;
  bool linearFilter = false;
  bool repeatTexture = false;
  RenderState renderState;
};

} // namespace celeste::render
