#include "animation.h"
#include <cstdio>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

void Frame::destroy() { this->texture->destroy(); }

Animation::Animation(const std::string &animFolder) {
  if (animFolder.empty()) {
    std::fprintf(stderr, "animFolder 不能为空\n");
    return;
  }

  std::string assertDir = CELESTE_ASSET_DIR;
  std::string folder;

  // 考虑是否需要编写资产管理器
  if (!animFolder.starts_with("/"))
    folder = assertDir + "/" + animFolder;
  else
    folder = assertDir + animFolder;

  if (folder.ends_with('/'))
    folder.pop_back();

  std::string infoFile = folder + "/info.json";

  std::ifstream file(infoFile);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开 %s\n", infoFile.c_str());
    return;
  }

  nlohmann::json j;
  try {
    // j.parse(file);
    file >> j;
  } catch (const nlohmann::json::parse_error &e) {
    std::fprintf(stderr, "JSON 解析失败: %s\n", e.what());
  }

  try {
    this->element = j.at("element").get<std::string>();
    this->id = j.at("id").get<std::string>();

    for (const auto &element : j.at("frames")) {
      std::string file = folder + "/" + element.at("file").get<std::string>();

      auto texture = std::make_shared<Texture>();
      if (!texture->load(file))
        continue;

      this->frames.emplace_back(std::move(texture));

      // Frame frame(&texture);
      // frames.push_back(frame);
      //
      // texture.destroy();
    }

  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "字段错误: %s\n", e.what());
  }
}

void Animation::play() {
  if (this->frames.empty())
    return;

  // 暂时简单处理，稍后引用时间戳
  this->currentFrame = this->currentFrame + 1 >= this->frames.size()
                           ? 0
                           : this->currentFrame + 1;
}

void Animation::clear() { this->currentFrame = 0; }

void Animation::destroy() {
  this->frames.clear();
  this->currentFrame = 0;
}
