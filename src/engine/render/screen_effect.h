#pragma once

#include "engine/render/blend_mode.h"
#include "engine/render/parameter.h"
#include "engine/render/render_target.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::render {

struct RenderFeatureInit;

struct ScreenTextureDesc {
  std::string uniform;
  // 资源根目录下的逻辑路径。
  std::string path;
};

struct ScreenEffectDesc {
  // 资源根目录下的逻辑路径。
  std::string fragmentPath;
  std::vector<ScreenTextureDesc> textures;
  BlendMode blend = BlendMode::None;
  RenderTargetFormat colorFormat = RenderTargetFormat::RGBA8;
};

// 全屏着色程序：封装 shader 编译、pipeline、全屏四边形与固定纹理。
// 参数布局由 shader 反射生成，调用方只按名字设置参数。
class ScreenEffect {
private:
  friend class ScreenRenderPass;
  struct Impl;
  std::unique_ptr<Impl> impl;

public:
  ScreenEffect();
  ~ScreenEffect();

  ScreenEffect(const ScreenEffect &) = delete;
  ScreenEffect &operator=(const ScreenEffect &) = delete;

  bool create(RenderFeatureInit &init, const ScreenEffectDesc &desc);
  void destroy();

  ParameterSet createParameters() const;
};

} // namespace celeste::render
