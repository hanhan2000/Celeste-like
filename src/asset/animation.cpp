#include "animation.h"
#include "asset/texture.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <glad/gl.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>

Animation::Animation() {}

Animation::~Animation() {
  this->id.clear();
  this->element.clear();

  this->currentFrame = 0;
  this->frames.clear();
}

bool Animation::load(const std::string &animFolder) {
  // 处理 info.json
  if (!std::filesystem::exists(animFolder)) {
    std::fprintf(stderr, "文件(夹)不存在: %s\n", animFolder.c_str());
    return false;
  }

  std::string infoFile;

  if (!std::filesystem::exists(animFolder)) {
    std::fprintf(stderr, "文件夹不存在: %s\n", animFolder.c_str());
    return false;
  }

  std::string folder = animFolder;
  if (folder.ends_with("/"))
    folder.pop_back();

  infoFile = animFolder + "/info.json";

  // 加载 info.json
  std::ifstream file(infoFile);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开 %s\n", infoFile.c_str());
    return false;
  }

  nlohmann::json j;
  try {
    file >> j;
  } catch (const nlohmann::json::parse_error &e) {
    std::fprintf(stderr, "JSON 解析失败: %s\n", e.what());
  }

  try {
    this->element = j.at("element").get<std::string>();
    this->id = j.at("id").get<std::string>();

    for (const auto &element : j.at("frames")) {
      std::string file = folder + "/" + element.at("file").get<std::string>();

      Texture *texture = new Texture();
      if (!texture->load(file)) {
        delete texture;
        continue;
      }

      Frame *frame = new Frame(texture);
      this->frames.emplace_back(frame);
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
    return false;
  }

  return true;
}

void Animation::play() {
  // 后续实现时间戳
  this->currentFrame = this->currentFrame + 1 >= this->frames.size()
                           ? 0
                           : this->currentFrame + 1;
}

Frame *Animation::getCurrentFrame() {
  if (this->frames.empty())
    return nullptr;

  return this->frames[this->currentFrame];
}

void Animation::clear() {
  this->frames.clear();
  this->currentFrame = 0;
}
