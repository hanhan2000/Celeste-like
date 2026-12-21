#include "game/asset/importer/json_animation_importer.h"

#include "engine/asset/asset.h"
#include "game/asset/player_frame.h"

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
using namespace celeste::render;

std::vector<std::string> JsonAnimationImporter::getExtensions() const {
  return {"json"};
}

bool JsonAnimationImporter::import(
    AssetManager &assetManager, const std::string &path,
    Animation &animationAsset) const {
  if (!std::filesystem::exists(path)) {
    std::fprintf(stderr, "文件不存在");
    return false;
  }

  if (std::filesystem::is_directory(path)) {
    std::fprintf(stderr, "Animation 需求特定格式的 json 文件");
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
      const std::vector<float> rect =
          element.at("rect").get<std::vector<float>>();
      const std::vector<float> offset =
          element.at("offset").get<std::vector<float>>();
      const std::vector<float> size =
          element.at("size").get<std::vector<float>>();
      const float in = element.at("in").get<float>();
      const float out = element.at("out").get<float>();

      Subtexture subtexture(texture.get(), size[0], size[1], rect[2], rect[3],
                            rect[0], rect[1]);
      subtexture.setOffsetX(-offset[0]);
      subtexture.setOffsetY(-offset[1]);

      const auto hair = element.find("hair");
      if (hair == element.end()) {
        frames.emplace_back(
            std::make_unique<animation::Frame>(in, out, subtexture));
        index++;
        continue;
      }

      const std::vector<float> hairOffset =
          hair->at("offset").get<std::vector<float>>();
      const int hairFrame = hair->at("frame").get<int>();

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
