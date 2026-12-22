#include "engine/render/importer/json_fullscreen_effect_importer.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace celeste::render {

namespace {

bool parsePropertyType(const std::string &type, EffectPropertyType &out) {
  if (type == "float") {
    out = EffectPropertyType::Float;
    return true;
  }
  if (type == "int") {
    out = EffectPropertyType::Int;
    return true;
  }
  if (type == "vec2") {
    out = EffectPropertyType::Vec2;
    return true;
  }
  if (type == "vec3") {
    out = EffectPropertyType::Vec3;
    return true;
  }
  if (type == "vec4") {
    out = EffectPropertyType::Vec4;
    return true;
  }
  if (type == "mat4") {
    out = EffectPropertyType::Mat4;
    return true;
  }
  if (type == "texture2d") {
    out = EffectPropertyType::Texture2D;
    return true;
  }
  return false;
}

bool parseInputSource(const std::string &source, EffectInputSource &out) {
  if (source == "previous") {
    out = EffectInputSource::Previous;
    return true;
  }
  if (source == "resource") {
    out = EffectInputSource::Resource;
    return true;
  }
  if (source == "property") {
    out = EffectInputSource::Property;
    return true;
  }
  return false;
}

bool parseTargetFormat(const std::string &format, RenderTargetFormat &out) {
  if (format == "rgba8") {
    out = RenderTargetFormat::RGBA8;
    return true;
  }
  if (format == "rgba16f") {
    out = RenderTargetFormat::RGBA16F;
    return true;
  }
  return false;
}

bool parseBlendMode(const std::string &blend, rhi::BlendMode &out) {
  if (blend == "none") {
    out = rhi::BlendMode::None;
    return true;
  }
  if (blend == "alpha") {
    out = rhi::BlendMode::Alpha;
    return true;
  }
  if (blend == "additive") {
    out = rhi::BlendMode::Additive;
    return true;
  }
  return false;
}

bool parseDefaultValue(const nlohmann::json &value,
                       EffectPropertyType type,
                       EffectPropertyDesc &property) {
  switch (type) {
  case EffectPropertyType::Float:
    property.defaultValue = value.get<float>();
    return true;
  case EffectPropertyType::Int:
    property.defaultValue = value.get<std::int32_t>();
    return true;
  case EffectPropertyType::Vec2:
    if (!value.is_array() || value.size() < 2)
      return false;
    property.defaultValue =
        math::Vec2{value.at(0).get<float>(), value.at(1).get<float>()};
    return true;
  case EffectPropertyType::Vec3:
    if (!value.is_array() || value.size() < 3)
      return false;
    property.defaultValue = math::Vec3{
        value.at(0).get<float>(), value.at(1).get<float>(),
        value.at(2).get<float>()};
    return true;
  case EffectPropertyType::Vec4:
    if (!value.is_array() || value.size() < 4)
      return false;
    property.defaultValue = math::Vec4{
        value.at(0).get<float>(), value.at(1).get<float>(),
        value.at(2).get<float>(), value.at(3).get<float>()};
    return true;
  case EffectPropertyType::Mat4: {
    if (!value.is_array() || value.size() < 16)
      return false;
    math::Mat4 matrix;
    for (std::size_t i = 0; i < 16; ++i)
      matrix.m[i] = value.at(i).get<float>();
    property.defaultValue = matrix;
    return true;
  }
  case EffectPropertyType::Texture2D:
    property.defaultTexturePath = value.get<std::string>();
    property.defaultValue = TextureResourceId{};
    return true;
  }
  return false;
}

bool parseProperties(const nlohmann::json &root,
                     std::vector<EffectPropertyDesc> &properties) {
  if (!root.contains("properties"))
    return true;
  if (!root.at("properties").is_array())
    return false;

  for (const auto &node : root.at("properties")) {
    if (!node.is_object() || !node.contains("name") ||
        !node.contains("type"))
      return false;

    EffectPropertyDesc property;
    property.name = node.at("name").get<std::string>();
    if (!parsePropertyType(node.at("type").get<std::string>(),
                           property.type))
      return false;

    if (node.contains("default")) {
      if (!parseDefaultValue(node.at("default"), property.type, property))
        return false;
    } else if (property.type == EffectPropertyType::Texture2D) {
      property.defaultValue = TextureResourceId{};
    } else {
      return false;
    }

    properties.push_back(std::move(property));
  }
  return true;
}

bool parsePasses(const nlohmann::json &root,
                 std::vector<FullscreenEffectPassDesc> &passes) {
  if (!root.contains("passes") || !root.at("passes").is_array() ||
      root.at("passes").empty())
    return false;

  for (const auto &node : root.at("passes")) {
    if (!node.is_object() || !node.contains("fragment"))
      return false;

    FullscreenEffectPassDesc pass;
    pass.fragmentPath = node.at("fragment").get<std::string>();
    if (node.contains("vertex"))
      pass.vertexPath = node.at("vertex").get<std::string>();

    if (node.contains("inputs")) {
      if (!node.at("inputs").is_array())
        return false;
      for (const auto &inputNode : node.at("inputs")) {
        if (!inputNode.is_object() || !inputNode.contains("uniform"))
          return false;

        EffectInputDesc input;
        input.uniform = inputNode.at("uniform").get<std::string>();
        if (inputNode.contains("source")) {
          if (!parseInputSource(inputNode.at("source").get<std::string>(),
                                input.source))
            return false;
        }
        if (inputNode.contains("name"))
          input.name = inputNode.at("name").get<std::string>();
        pass.inputs.push_back(std::move(input));
      }
    }

    if (node.contains("format")) {
      RenderTargetFormat format;
      if (!parseTargetFormat(node.at("format").get<std::string>(), format))
        return false;
      pass.format = format;
    }
    if (node.contains("resolutionScale"))
      pass.resolutionScale = node.at("resolutionScale").get<float>();
    if (node.contains("linear"))
      pass.linear = node.at("linear").get<bool>();
    if (node.contains("blend")) {
      if (!parseBlendMode(node.at("blend").get<std::string>(), pass.blend))
        return false;
    }

    passes.push_back(std::move(pass));
  }
  return true;
}

}

std::vector<std::string> JsonFullscreenEffectImporter::getExtensions() const {
  return {"json"};
}

bool JsonFullscreenEffectImporter::import(asset::AssetManager &assetManager,
                                          const std::string &path,
                                          FullscreenEffect &effect) const {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  FullscreenEffectDesc desc;
  try {
    nlohmann::json root;
    file >> root;
    if (!parseProperties(root, desc.properties) ||
        !parsePasses(root, desc.passes))
      return false;
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  return effect.create(assetManager, desc);
}

}
