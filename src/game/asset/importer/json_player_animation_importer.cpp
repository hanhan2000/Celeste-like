#include "game/asset/importer/json_player_animation_importer.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;

std::vector<std::string> JsonPlayerAnimationImporter::getExtensions() const {
  return {"json"};
}

bool JsonPlayerAnimationImporter::import(
    AssetManager &assetManager, const std::string &path,
    PlayerAnimation &animationAsset) const {
  if (!std::filesystem::exists(path)) {
    std::fprintf(stderr, "文件不存在");
    return false;
  }

  if (std::filesystem::is_directory(path)) {
    std::fprintf(stderr, "PlayerAnimation 需求特定格式的 json 文件");
    return false;
  }

  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开 %s\n", path.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::parse_error &e) {
    std::fprintf(stderr, "JSON 解析失败: %s\n", e.what());
    return false;
  }

  try {
    std::shared_ptr<Texture> texture =
        assetManager.acquire<Texture>(root.at("source").get<std::string>());
    if (texture == nullptr)
      return false;

    const bool loop = root.at("loop").get<bool>();
    std::vector<std::unique_ptr<animation::Frame>> frames;

    int index = 0;
    for (const auto &element : root.at("frames")) {
      std::vector<float> rect = element.at("rect").get<std::vector<float>>();

      float x = rect[0];
      float y = rect[1];
      float width = rect[2];
      float height = rect[3];

      std::vector<float> offset =
          element.at("offset").get<std::vector<float>>();

      float offsetX = offset[0];
      float offsetY = offset[1];

      std::vector<float> size = element.at("size").get<std::vector<float>>();
      float sourceWidth = size[0];
      float sourceHeight = size[1];

      float in = element.at("in").get<float>();
      float out = element.at("out").get<float>();

      auto hair = element.at("hair");
      std::vector<float> hairOffset =
          hair.at("offset").get<std::vector<float>>();
      int hairFrame = hair.at("frame").get<int>();

      Subtexture subtexture(texture.get(), sourceWidth, sourceHeight, width,
                            height, x, y);
      subtexture.setOffsetX(-offsetX);
      subtexture.setOffsetY(-offsetY);

      frames.emplace_back(std::make_unique<PlayerFrame>(
          index++, in, out, subtexture, hairOffset[0], hairOffset[1],
          hairFrame));
    }

    return animationAsset.create(std::move(texture), loop, std::move(frames));
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
    return false;
  }
}

} // namespace celeste::game
