#pragma once

#include "engine/render/color.h"
#include "engine/render/render_state.h"

#include <string>

namespace celeste::render {

struct MaterialDesc {
  std::string vertexPath;
  std::string fragmentPath;
  Color baseColor{Color::WHITE};
  std::string texturePath;
  bool flipTextureV = false;
  bool textureSRGB = false;
  bool linearFilter = false;
  bool repeatTexture = false;
  RenderState renderState;
};

} // namespace celeste::render
