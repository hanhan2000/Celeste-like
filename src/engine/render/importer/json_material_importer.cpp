#include "engine/render/importer/json_material_importer.h"

#include "engine/render/material_desc.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace celeste::render {

namespace {

CullMode parseCullMode(const std::string &value) {
  if (value == "none")
    return CullMode::None;
  if (value == "front")
    return CullMode::Front;

  return CullMode::Back;
}

bool parseMaterial(const std::string &path, MaterialDesc &desc) {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;

    desc.vertexPath = root.at("vertex").get<std::string>();
    desc.fragmentPath = root.at("fragment").get<std::string>();

    if (root.contains("baseColor")) {
      const auto &color = root.at("baseColor");
      desc.baseColor = Color{color.at(0).get<float>(),
                             color.at(1).get<float>(),
                             color.at(2).get<float>(),
                             color.size() > 3 ? color.at(3).get<float>()
                                              : 1.0f};
    }

    if (root.contains("texture"))
      desc.texturePath = root.at("texture").get<std::string>();

    if (root.contains("textureOptions")) {
      const auto &options = root.at("textureOptions");
      if (options.contains("flipV"))
        desc.flipTextureV = options.at("flipV").get<bool>();
      if (options.contains("srgb"))
        desc.textureSRGB = options.at("srgb").get<bool>();
      if (options.contains("filter"))
        desc.linearFilter = options.at("filter").get<std::string>() == "linear";
      if (options.contains("wrap"))
        desc.repeatTexture = options.at("wrap").get<std::string>() == "repeat";
    }

    if (root.contains("renderState")) {
      const auto &state = root.at("renderState");
      if (state.contains("depthTest"))
        desc.renderState.depthTest = state.at("depthTest").get<bool>();
      if (state.contains("depthWrite"))
        desc.renderState.depthWrite = state.at("depthWrite").get<bool>();
      if (state.contains("blend"))
        desc.renderState.blend = state.at("blend").get<bool>();
      if (state.contains("cull"))
        desc.renderState.cull =
            parseCullMode(state.at("cull").get<std::string>());
    }
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  return true;
}

} // namespace

std::vector<std::string> JsonMaterialImporter::getExtensions() const {
  return {"json"};
}

bool JsonMaterialImporter::import(asset::AssetManager &assetManager,
                                  const std::string &path,
                                  Material &material) const {
  MaterialDesc desc;
  if (!parseMaterial(path, desc))
    return false;

  return material.create(assetManager, desc);
}

} // namespace celeste::render
