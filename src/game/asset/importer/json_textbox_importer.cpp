#include "game/asset/importer/json_textbox_importer.h"

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

std::vector<std::string> JsonTextboxImporter::getExtensions() const {
  return {"json"};
}

bool JsonTextboxImporter::import(AssetManager &assetManager,
                                 const std::string &path,
                                 TextboxAsset &textbox) const {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开文本框样式: %s\n", path.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "文本框样式解析失败: %s: %s\n", path.c_str(),
                 e.what());
    return false;
  }

  std::unordered_map<std::string, TextboxStyleData> styles;
  try {
    if (!root.is_object()) {
      std::fprintf(stderr, "文本框样式字段错误: %s: 根节点必须是对象\n",
                   path.c_str());
      return false;
    }

    for (auto it = root.begin(); it != root.end(); ++it) {
      const nlohmann::json &value = it.value();
      TextboxStyleData style;
      style.texture =
          assetManager.acquire<Texture>(value.at("texture").get<std::string>());
      if (style.texture == nullptr)
        return false;
      style.texture->setLinear(true);

      style.frameWidth = value.at("frameWidth").get<float>();
      style.frameHeight = value.at("frameHeight").get<float>();
      style.offsetX = value.value("offsetX", 0.0f);
      style.offsetY = value.value("offsetY", 0.0f);
      if (style.frameWidth <= 0.0f || style.frameHeight <= 0.0f) {
        std::fprintf(stderr,
                     "文本框样式字段错误: %s: %s 的 frame 尺寸必须大于 0\n",
                     path.c_str(), it.key().c_str());
        return false;
      }

      styles.emplace(it.key(), std::move(style));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "文本框样式字段错误: %s: %s\n", path.c_str(),
                 e.what());
    return false;
  }

  textbox.set(std::move(styles));
  return true;
}

} // namespace celeste::game
