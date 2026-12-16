#include "game/asset/player_animation.h"

#include "engine/asset/texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <glad/gl.h>
#include <memory>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

void PlayerAnimation::play(float dt) {
  if (this->frames.empty())
    return;

  const float total = this->frames.back()->getOut();

  this->elapsed += dt;

  if (this->loop)
    this->elapsed = std::fmod(this->elapsed, total);
  else if (this->elapsed > total)
    this->elapsed = total;

  const auto it = std::upper_bound(
      this->frames.begin(), this->frames.end(), this->elapsed,
      [](float value, const std::unique_ptr<PlayerFrame> &frame) {
        return value < frame->getIn();
      });

  this->currentFrame =
      std::max(0, static_cast<int>(it - this->frames.begin()) - 1);
}

bool PlayerAnimation::load(AssetManager &assetManager,
                           const std::string &path) {
  if (!std::filesystem::exists(path)) {
    std::fprintf(stderr, "文件不存在");
    return false;
  }

  if (std::filesystem::is_directory(path)) {
    std::fprintf(stderr, "SimpleAnimation 需求特定格式的 json 文件");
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
  }

  try {
    this->texture =
        assetManager.get<Texture>(j.at("source").get<std::string>());
    this->loop = j.at("loop").get<bool>();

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

      Subtexture subtexture(texture, sourceWidth, sourceHeight, width, height,
                            x, y);
      subtexture.setOffsetX(-offsetX);
      subtexture.setOffsetY(-offsetY);

      this->frames.push_back(std::make_unique<PlayerFrame>(
          in, out, subtexture, hairOffset[0], hairOffset[1], hairFrame));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
    return false;
  }

  return true;
}

void PlayerAnimation::clear() {
  this->currentFrame = 0;
  this->elapsed = 0.0f;
}

const Frame *PlayerAnimation::getCurrentFrame() const {
  if (this->frames.empty())
    return nullptr;

  if (this->currentFrame < 0 || this->currentFrame >= this->frames.size())
    return nullptr;

  return this->frames[this->currentFrame].get();
}

const Frame *PlayerAnimation::getNextFrame() const {
  return this->currentFrame + 1 >= this->frames.size()
             ? this->frames.front().get()
             : this->frames[this->currentFrame + 1].get();
}
