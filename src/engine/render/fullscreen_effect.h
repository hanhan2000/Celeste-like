#pragma once

#include "engine/asset/asset.h"
#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/render/render_resource_id.h"
#include "engine/render/render_target.h"
#include "engine/rhi/types.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::render {

class FullscreenEffect;
class Texture;

enum class EffectPropertyType {
  Float,
  Int,
  Vec2,
  Vec3,
  Vec4,
  Mat4,
  Texture2D,
};

using EffectPropertyValue = std::variant<
    float, std::int32_t, math::Vec2, math::Vec3, math::Vec4,
    math::Mat4, TextureResourceId>;

// 非纹理属性按声明顺序以 std140 布局打包进 EffectParams UBO；
// shader 中 block 的成员顺序和类型必须与声明一致。纹理属性不进入 UBO。
struct EffectPropertyDesc {
  std::string name;
  EffectPropertyType type = EffectPropertyType::Float;
  EffectPropertyValue defaultValue = 0.0f;
  std::string defaultTexturePath;
};

enum class EffectInputSource {
  Previous,
  Resource,
  Property,
};

struct EffectInputDesc {
  std::string uniform;
  EffectInputSource source = EffectInputSource::Previous;
  // Resource 支持: scene、sceneDepth、shadow、glow、layerColor、viewColor。
  // Property 对应 Texture2D 属性名。输入按数组顺序占用纹理槽 0..N-1。
  std::string name;
};

struct FullscreenEffectPassDesc {
  // 为空时使用引擎内置的全屏顶点着色器。
  std::string vertexPath;
  std::string fragmentPath;
  std::vector<EffectInputDesc> inputs;
  // 空时沿用效果输入格式；最后一个 pass 必须与效果输入格式、尺寸一致。
  std::optional<RenderTargetFormat> format;
  float resolutionScale = 1.0f;
  bool linear = true;
  // 非 None 时先把上一级颜色复制到目标，再在上一级颜色上混合。
  rhi::BlendMode blend = rhi::BlendMode::None;
};

struct FullscreenEffectDesc {
  std::vector<EffectPropertyDesc> properties;
  std::vector<FullscreenEffectPassDesc> passes;
};

struct FullscreenEffectInstance {
  std::shared_ptr<const FullscreenEffect> effect;
  std::vector<EffectPropertyValue> values;
  bool enabled = true;

  bool set(std::string_view name, EffectPropertyValue value);
};

class FullscreenEffect final : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "fullscreen_effect";

private:
  std::vector<EffectPropertyDesc> properties;
  std::vector<FullscreenEffectPassDesc> passes;
  std::vector<EffectPropertyValue> defaultValues;
  std::vector<std::shared_ptr<Texture>> defaultTextures;

public:
  bool create(asset::AssetManager &assetManager,
              const FullscreenEffectDesc &desc);

  const std::vector<EffectPropertyDesc> &getProperties() const {
    return this->properties;
  }

  const std::vector<FullscreenEffectPassDesc> &getPasses() const {
    return this->passes;
  }

  const std::vector<EffectPropertyValue> &getDefaultValues() const {
    return this->defaultValues;
  }

  std::size_t findProperty(std::string_view name) const;
  FullscreenEffectInstance createInstance() const;
};

bool effectValueMatchesType(EffectPropertyType type,
                            const EffectPropertyValue &value);

}
