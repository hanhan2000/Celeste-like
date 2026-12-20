#include "game/asset/importer/json_script_importer.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>
#include <vector>

namespace celeste::game {

std::vector<std::string> JsonScriptImporter::getExtensions() const {
  return {"json"};
}

bool JsonScriptImporter::import(asset::AssetManager &,
                                const std::string &path,
                                script::ScriptAsset &scriptAsset) const {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开脚本: %s\n", path.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "脚本解析失败: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  std::vector<script::Step> steps;
  try {
    for (const auto &item : root.at("steps")) {
      script::Step step;
      step.command = item.at("op").get<std::string>();

      if (item.contains("args")) {
        for (auto it = item.at("args").begin(); it != item.at("args").end();
             ++it) {
          const nlohmann::json &value = it.value();
          if (value.is_boolean())
            step.args.emplace(it.key(), value.get<bool>());
          else if (value.is_number())
            step.args.emplace(it.key(), value.get<float>());
          else if (value.is_string())
            step.args.emplace(it.key(), value.get<std::string>());
          else {
            std::fprintf(stderr, "脚本参数不支持: %s: %s.%s\n", path.c_str(),
                         step.command.c_str(), it.key().c_str());
            return false;
          }
        }
      }

      steps.push_back(std::move(step));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "脚本字段错误: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  scriptAsset.setSteps(std::move(steps));
  return true;
}

} // namespace celeste::game
