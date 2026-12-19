#include "engine/render/material.h"

#include "engine/asset/asset.h"

#include <fstream>
#include <glad/gl.h>
#include <nlohmann/json.hpp>
#include <string>

namespace {

CullMode parseCullMode(const std::string &value) {
  if (value == "none")
    return CullMode::None;
  if (value == "front")
    return CullMode::Front;

  return CullMode::Back;
}

} // namespace

bool Material::load(AssetManager &assetManager, const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;

    const std::string vertexPath = root.at("vertex").get<std::string>();
    const std::string fragmentPath = root.at("fragment").get<std::string>();
    if (!this->shader.load(assetManager.getPath(vertexPath),
                           assetManager.getPath(fragmentPath)))
      return false;

    if (root.contains("baseColor")) {
      const auto &color = root.at("baseColor");
      this->baseColor = Color{color.at(0).get<float>(), color.at(1).get<float>(),
                              color.at(2).get<float>(),
                              color.size() > 3 ? color.at(3).get<float>()
                                               : 1.0f};
    }

    if (root.contains("texture")) {
      const std::string texturePath = root.at("texture").get<std::string>();
      this->baseColorTexture = assetManager.acquire<Texture>(texturePath);
    }

    if (root.contains("textureOptions")) {
      const auto &options = root.at("textureOptions");
      if (options.contains("flipV"))
        this->flipTextureV = options.at("flipV").get<bool>();
      if (options.contains("srgb"))
        this->textureSRGB = options.at("srgb").get<bool>();
      if (options.contains("filter"))
        this->linearFilter =
            options.at("filter").get<std::string>() == "linear";
      if (options.contains("wrap"))
        this->repeatTexture =
            options.at("wrap").get<std::string>() == "repeat";
    }

    if (root.contains("renderState")) {
      const auto &state = root.at("renderState");
      if (state.contains("depthTest"))
        this->state.depthTest = state.at("depthTest").get<bool>();
      if (state.contains("depthWrite"))
        this->state.depthWrite = state.at("depthWrite").get<bool>();
      if (state.contains("blend"))
        this->state.blend = state.at("blend").get<bool>();
      if (state.contains("cull"))
        this->state.cull =
            parseCullMode(state.at("cull").get<std::string>());
    }
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  return true;
}

void Material::bind() const {
  this->shader.use();
  this->state.apply();

  this->shader.setVec4("uBaseColor", this->baseColor.r, this->baseColor.g,
                       this->baseColor.b, this->baseColor.a);
  this->shader.setInt("uHasBaseColorTexture",
                      this->baseColorTexture != nullptr ? 1 : 0);
  this->shader.setInt("uFlipV", this->flipTextureV ? 1 : 0);
  this->shader.setInt("uTextureSRGB", this->textureSRGB ? 1 : 0);

  if (this->baseColorTexture != nullptr) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, this->baseColorTexture->getId());
    this->shader.setInt("uBaseColorTexture", 0);
    const GLint filter = this->linearFilter ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    const GLint wrap = this->repeatTexture ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  }
}
