#include "game/asset/texture_atlas.h"

#include "engine/service/service_host.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <utility>

TextureAtlas::TextureAtlas(std::string indexPath)
    : indexPath(std::move(indexPath)) {}

bool TextureAtlas::initialize(ServiceHost &host) {
  AssetManager *assets = host.require<AssetManager>();
  if (assets == nullptr)
    return false;

  return this->load(*assets, this->indexPath);
}

void TextureAtlas::shutdown() { this->frames.clear(); }

std::string TextureAtlas::normalize(std::string_view name) {
  std::string result(name);
  std::replace(result.begin(), result.end(), '\\', '/');

  if (result.ends_with(".png"))
    result.resize(result.size() - 4);

  return result;
}

bool TextureAtlas::load(AssetManager &assetManager,
                        const std::string &indexPath) {
  this->frames.clear();

  std::ifstream file(assetManager.getPath(indexPath));
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开图集索引: %s\n", indexPath.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &) {
    std::fprintf(stderr, "图集索引解析失败: %s\n", indexPath.c_str());
    return false;
  }

  const std::string sheetPath = std::filesystem::path(indexPath)
                                    .replace_filename("sheet.png")
                                    .generic_string();
  Texture *texture = assetManager.get<Texture>(sheetPath);
  if (texture == nullptr)
    return false;

  try {
    const auto &subs = root.at("subs");
    this->frames.reserve(subs.size());

    for (const auto &sub : subs) {
      const std::string name =
          TextureAtlas::normalize(sub.at("name").get<std::string>());

      const float x = sub.at("x").get<float>();
      const float y = sub.at("y").get<float>();
      const float width = sub.at("w").get<float>();
      const float height = sub.at("h").get<float>();

      const float frameWidth =
          sub.contains("frame_w") ? sub.at("frame_w").get<float>() : width;
      const float frameHeight =
          sub.contains("frame_h") ? sub.at("frame_h").get<float>() : height;
      const float offsetX =
          sub.contains("offset_x") ? sub.at("offset_x").get<float>() : 0.0f;
      const float offsetY =
          sub.contains("offset_y") ? sub.at("offset_y").get<float>() : 0.0f;

      Subtexture frame(texture, frameWidth, frameHeight, width, height, x, y);
      frame.setOffsetX(-offsetX);
      frame.setOffsetY(-offsetY);

      this->frames.emplace(name, std::move(frame));
    }
  } catch (const nlohmann::json::exception &) {
    std::fprintf(stderr, "图集索引字段错误: %s\n", indexPath.c_str());
    this->frames.clear();
    return false;
  }

  return !this->frames.empty();
}

const Subtexture *TextureAtlas::get(std::string_view name) const {
  const std::string key = TextureAtlas::normalize(name);
  const auto it = this->frames.find(key);

  if (it == this->frames.end())
    return nullptr;

  return &it->second;
}
