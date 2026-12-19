#include "game/asset/player_animation.h"

#include "engine/asset/texture.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

bool PlayerAnimation::load(AssetManager &assetManager,
                           const std::string &path) {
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

  nlohmann::json j;
  try {
    file >> j;
  } catch (const nlohmann::json::parse_error &e) {
    std::fprintf(stderr, "JSON 解析失败: %s\n", e.what());
    return false;
  }

  try {
    this->texture =
        assetManager.acquire<Texture>(j.at("source").get<std::string>());
    if (this->texture == nullptr)
      return false;
    this->loop = j.at("loop").get<bool>();

    int index = 0;
    for (const auto &element : j.at("frames")) {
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

      Subtexture subtexture(this->texture.get(), sourceWidth, sourceHeight,
                            width, height, x, y);
      subtexture.setOffsetX(-offsetX);
      subtexture.setOffsetY(-offsetY);

      this->frames.push_back(std::make_unique<PlayerFrame>(
          index++, in, out, subtexture, hairOffset[0], hairOffset[1],
          hairFrame));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
    return false;
  }

  return true;
}
