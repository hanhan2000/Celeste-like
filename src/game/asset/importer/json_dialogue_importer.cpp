#include "game/asset/importer/json_dialogue_importer.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;

std::vector<std::string> JsonDialogueImporter::getExtensions() const {
  return {"json"};
}

bool JsonDialogueImporter::import(AssetManager &, const std::string &path,
                                  DialogueAsset &dialogue) const {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开对白文件: %s\n", path.c_str());
    return false;
  }

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "对白解析失败: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  std::unordered_map<std::string, std::vector<DialogueLine>> dialogues;

  try {
    for (auto it = root.begin(); it != root.end(); ++it) {
      std::vector<DialogueLine> lines;
      for (const auto &item : it.value()) {
        DialogueLine line;
        line.speaker = item.value("speaker", "");
        line.text = item.at("text").get<std::string>();
        lines.push_back(std::move(line));
      }
      dialogues.emplace(it.key(), std::move(lines));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "对白字段错误: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  dialogue.set(std::move(dialogues));
  return true;
}

} // namespace celeste::game
