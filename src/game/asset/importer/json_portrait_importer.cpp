#include "game/asset/importer/json_portrait_importer.h"

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

std::vector<std::string> JsonPortraitImporter::getExtensions() const {
  return {"json"};
}

bool JsonPortraitImporter::import(AssetManager &assetManager,
                                  const std::string &path,
                                  PortraitAsset &portrait) const {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开头像文件: %s\n", path.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "头像解析失败: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  std::unordered_map<std::string, PortraitSpriteData> sprites;
  try {
    const nlohmann::json &spriteValues = root.at("sprites");
    for (auto it = spriteValues.begin(); it != spriteValues.end(); ++it) {
      const nlohmann::json &value = it.value();
      PortraitSpriteData sprite;
      sprite.texture = assetManager.acquire<Texture>(
          value.at("texture").get<std::string>());
      if (sprite.texture == nullptr)
        return false;
      sprite.texture->setLinear(true);

      sprite.frameSize = value.value("frameSize", 160.0f);
      sprite.textbox = value.value("textbox", "default");
      if (sprite.frameSize <= 0.0f) {
        std::fprintf(stderr, "头像字段错误: %s: frameSize 必须大于 0\n",
                     path.c_str());
        return false;
      }

      const nlohmann::json &animationValues = value.at("animations");
      for (auto animIt = animationValues.begin();
           animIt != animationValues.end(); ++animIt) {
        const nlohmann::json &animationValue = animIt.value();
        PortraitAnimation animation;
        animation.delay = animationValue.value("delay", 0.1f);
        if (animation.delay <= 0.0f) {
          std::fprintf(stderr, "头像字段错误: %s: delay 必须大于 0\n",
                       path.c_str());
          return false;
        }

        for (const auto &frameValue : animationValue.at("frames")) {
          const std::vector<float> rect =
              frameValue.get<std::vector<float>>();
          if (rect.size() < 4) {
            std::fprintf(stderr,
                         "头像字段错误: %s: frames 每项需要 4 个数值\n",
                         path.c_str());
            return false;
          }
          animation.frames.push_back(PortraitFrame{
              rect.at(0), rect.at(1), rect.at(2), rect.at(3)});
        }
        if (animation.frames.empty()) {
          std::fprintf(stderr, "头像字段错误: %s: 动画 %s 没有帧\n",
                       path.c_str(), animIt.key().c_str());
          return false;
        }

        for (const auto &linkValue :
             animationValue.value("next", nlohmann::json::array())) {
          animation.next.push_back(PortraitLink{
              linkValue.at("animation").get<std::string>(),
              linkValue.value("weight", 1.0f)});
        }
        sprite.animations.emplace(animIt.key(), std::move(animation));
      }
      sprites.emplace(it.key(), std::move(sprite));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "头像字段错误: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  portrait.set(std::move(sprites));
  return true;
}

} // namespace celeste::game
