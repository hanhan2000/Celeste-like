#include "engine/animation/animation.h"

#include "engine/asset/texture.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

const Frame *Animation::getFrame(float time) const {
  if (this->frames.empty())
    return nullptr;

  if (time < 0.0f)
    time = 0.0f;

  const auto it = std::upper_bound(
      this->frames.begin(), this->frames.end(), time,
      [](float value, const std::unique_ptr<Frame> &frame) {
        return value < frame->getIn();
      });

  const int index =
      std::max(0, static_cast<int>(it - this->frames.begin()) - 1);

  return this->frames[static_cast<size_t>(index)].get();
}

float Animation::getDuration() const {
  if (this->frames.empty())
    return 0.0f;

  return this->frames.back()->getOut();
}

bool Animation::isLoop() const { return this->loop; }

bool SimpleAnimation::load(AssetManager &assetManager,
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
    return false;
  }

  try {
    this->texture =
        assetManager.acquire<Texture>(j.at("source").get<std::string>());
    if (this->texture == nullptr)
      return false;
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

      Subtexture subtexture(this->texture.get(), sourceWidth, sourceHeight,
                            width, height, x, y);
      subtexture.setOffsetX(-offsetX);
      subtexture.setOffsetY(-offsetY);

      this->frames.push_back(std::make_unique<Frame>(in, out, subtexture));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
    return false;
  }

  return true;
}
