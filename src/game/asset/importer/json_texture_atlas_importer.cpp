#include "game/asset/importer/json_texture_atlas_importer.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

std::vector<std::string> JsonTextureAtlasImporter::getExtensions() const {
  return {"json"};
}

bool JsonTextureAtlasImporter::import(AssetManager &assetManager,
                                      const std::string &indexPath,
                                      TextureAtlas &atlas) const {
  std::ifstream file(indexPath);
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
  std::string sheetKey = sheetPath;
  const std::string &assetRoot = assetManager.getRoot();
  if (sheetKey.size() > assetRoot.size() &&
      sheetKey.compare(0, assetRoot.size(), assetRoot) == 0 &&
      sheetKey[assetRoot.size()] == '/')
    sheetKey = sheetKey.substr(assetRoot.size() + 1);

  std::shared_ptr<Texture> texture = assetManager.acquire<Texture>(sheetKey);
  if (texture == nullptr)
    return false;

  std::unordered_map<std::string, Subtexture> frames;

  try {
    const auto &subs = root.at("subs");
    frames.reserve(subs.size());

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

      Subtexture frame(texture.get(), frameWidth, frameHeight, width, height, x,
                       y);
      frame.setOffsetX(-offsetX);
      frame.setOffsetY(-offsetY);

      frames.emplace(name, std::move(frame));
    }
  } catch (const nlohmann::json::exception &) {
    std::fprintf(stderr, "图集索引字段错误: %s\n", indexPath.c_str());
    return false;
  }

  return atlas.create(std::move(texture), std::move(frames));
}

} // namespace celeste::game
