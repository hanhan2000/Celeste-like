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

  std::unordered_map<std::string, DialogueScript> dialogues;

  try {
    for (auto it = root.begin(); it != root.end(); ++it) {
      const nlohmann::json &value = it.value();
      DialogueScript script;

      const std::string anchor = value.value("anchor", "top");
      if (anchor == "middle")
        script.anchor = DialogueAnchor::Middle;
      else if (anchor == "bottom")
        script.anchor = DialogueAnchor::Bottom;
      else
        script.anchor = DialogueAnchor::Top;

      for (const auto &item : value.at("entries")) {
        if (item.contains("trigger")) {
          DialogueTrigger trigger;
          trigger.index = item.at("trigger").get<int>();
          trigger.silent = item.value("silent", false);
          script.entries.emplace_back(trigger);
          continue;
        }

        DialogueLine line;
        line.speaker = item.value("speaker", "");
        line.text = item.at("text").get<std::string>();
        script.entries.emplace_back(std::move(line));
      }

      dialogues.emplace(it.key(), std::move(script));
    }
  } catch (const nlohmann::json::exception &e) {
    std::fprintf(stderr, "对白字段错误: %s: %s\n", path.c_str(), e.what());
    return false;
  }

  dialogue.set(std::move(dialogues));
  return true;
}

} // namespace celeste::game
