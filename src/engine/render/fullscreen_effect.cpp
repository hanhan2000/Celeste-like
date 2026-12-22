#include "engine/render/fullscreen_effect.h"

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>

namespace celeste::render {

bool effectValueMatchesType(EffectPropertyType type,
                            const EffectPropertyValue &value) {
  switch (type) {
  case EffectPropertyType::Float:
    return std::holds_alternative<float>(value);
  case EffectPropertyType::Int:
    return std::holds_alternative<std::int32_t>(value);
  case EffectPropertyType::Vec2:
    return std::holds_alternative<math::Vec2>(value);
  case EffectPropertyType::Vec3:
    return std::holds_alternative<math::Vec3>(value);
  case EffectPropertyType::Vec4:
    return std::holds_alternative<math::Vec4>(value);
  case EffectPropertyType::Mat4:
    return std::holds_alternative<math::Mat4>(value);
  case EffectPropertyType::Texture2D:
    return std::holds_alternative<TextureResourceId>(value);
  }
  return false;
}

bool FullscreenEffectInstance::set(std::string_view name,
                                   EffectPropertyValue value) {
  if (this->effect == nullptr)
    return false;

  const std::size_t index = this->effect->findProperty(name);
  const auto &properties = this->effect->getProperties();
  if (index >= properties.size())
    return false;
  if (!effectValueMatchesType(properties[index].type, value))
    return false;

  if (this->values.size() != properties.size())
    this->values = this->effect->getDefaultValues();
  if (index >= this->values.size())
    return false;

  this->values[index] = std::move(value);
  return true;
}

std::size_t FullscreenEffect::findProperty(std::string_view name) const {
  for (std::size_t i = 0; i < this->properties.size(); ++i) {
    if (this->properties[i].name == name)
      return i;
  }
  return static_cast<std::size_t>(-1);
}

bool FullscreenEffect::create(asset::AssetManager &assetManager,
                              const FullscreenEffectDesc &desc) {
  if (desc.passes.empty()) {
    std::fprintf(stderr, "FullscreenEffect: 至少需要一个 pass\n");
    return false;
  }

  std::vector<EffectPropertyDesc> properties;
  std::vector<EffectPropertyValue> defaultValues;
  std::vector<std::shared_ptr<Texture>> defaultTextures;

  for (const EffectPropertyDesc &source : desc.properties) {
    if (source.name.empty()) {
      std::fprintf(stderr, "FullscreenEffect: 属性名为空\n");
      return false;
    }
    if (std::any_of(properties.begin(), properties.end(),
                    [&source](const EffectPropertyDesc &property) {
                      return property.name == source.name;
                    })) {
      std::fprintf(stderr, "FullscreenEffect: 属性重复: %s\n",
                   source.name.c_str());
      return false;
    }

    EffectPropertyDesc property = source;
    EffectPropertyValue defaultValue = source.defaultValue;

    if (property.type == EffectPropertyType::Texture2D) {
      TextureResourceId textureId;
      if (!property.defaultTexturePath.empty()) {
        std::shared_ptr<Texture> texture =
            assetManager.acquire<Texture>(property.defaultTexturePath);
        if (texture == nullptr) {
          std::fprintf(stderr, "FullscreenEffect: 默认纹理加载失败: %s\n",
                       property.defaultTexturePath.c_str());
          return false;
        }
        textureId = texture->getRenderResourceId();
        defaultTextures.push_back(std::move(texture));
      }
      defaultValue = textureId;
      property.defaultTexturePath.clear();
    } else if (!effectValueMatchesType(property.type, defaultValue)) {
      std::fprintf(stderr, "FullscreenEffect: 属性默认值类型不匹配: %s\n",
                   property.name.c_str());
      return false;
    }

    properties.push_back(std::move(property));
    defaultValues.push_back(std::move(defaultValue));
  }

  std::vector<FullscreenEffectPassDesc> passes;
  passes.reserve(desc.passes.size());

  for (std::size_t i = 0; i < desc.passes.size(); ++i) {
    const FullscreenEffectPassDesc &source = desc.passes[i];
    if (source.fragmentPath.empty()) {
      std::fprintf(stderr, "FullscreenEffect: 第 %zu 个 pass 缺少 fragment\n",
                   i);
      return false;
    }
    if (source.resolutionScale <= 0.0f ||
        !std::isfinite(source.resolutionScale)) {
      std::fprintf(stderr, "FullscreenEffect: 第 %zu 个 pass 分辨率缩放无效\n",
                   i);
      return false;
    }
    if (source.format.has_value() &&
        source.format.value() == RenderTargetFormat::Depth24) {
      std::fprintf(stderr, "FullscreenEffect: 第 %zu 个 pass 不能输出深度\n",
                   i);
      return false;
    }

    FullscreenEffectPassDesc pass = source;
    const std::string vertexPath =
        pass.vertexPath.empty() ? "shaders/post/quad.vert" : pass.vertexPath;
    pass.vertexPath = assetManager.getPath(vertexPath);
    pass.fragmentPath = assetManager.getPath(pass.fragmentPath);

    for (const EffectInputDesc &input : pass.inputs) {
      if (input.uniform.empty()) {
        std::fprintf(stderr, "FullscreenEffect: pass %zu 输入 uniform 为空\n",
                     i);
        return false;
      }
      if (input.source == EffectInputSource::Resource && input.name.empty()) {
        std::fprintf(stderr, "FullscreenEffect: pass %zu 资源名为空\n", i);
        return false;
      }
      if (input.source == EffectInputSource::Property) {
        const auto found =
            std::find_if(properties.begin(), properties.end(),
                         [&input](const EffectPropertyDesc &desc) {
                           return desc.name == input.name;
                         });
        if (found == properties.end() ||
            found->type != EffectPropertyType::Texture2D) {
          std::fprintf(stderr,
                       "FullscreenEffect: pass %zu 引用了不存在的纹理属性: %s\n",
                       i, input.name.c_str());
          return false;
        }
      }
    }

    passes.push_back(std::move(pass));
  }

  if (std::abs(passes.back().resolutionScale - 1.0f) > 0.0001f) {
    std::fprintf(stderr,
                 "FullscreenEffect: 最后一个 pass 必须输出 View 全分辨率\n");
    return false;
  }

  this->properties = std::move(properties);
  this->defaultValues = std::move(defaultValues);
  this->defaultTextures = std::move(defaultTextures);
  this->passes = std::move(passes);
  return true;
}

FullscreenEffectInstance FullscreenEffect::createInstance() const {
  FullscreenEffectInstance instance;
  instance.effect =
      std::static_pointer_cast<const FullscreenEffect>(this->shared_from_this());
  instance.values = this->defaultValues;
  return instance;
}

}
