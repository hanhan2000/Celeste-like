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
          const nlohmann::json &triggerValue = item.at("trigger");
          if (triggerValue.is_string()) {
            trigger.id = triggerValue.get<std::string>();
          } else if (triggerValue.is_number_integer() ||
                     triggerValue.is_number_unsigned()) {
            trigger.id = std::to_string(triggerValue.get<int>());
          } else {
            std::fprintf(stderr,
                         "对白字段错误: %s: trigger 必须是字符串或整数\n",
                         path.c_str());
            return false;
          }
          trigger.silent = item.value("silent", false);
          script.entries.emplace_back(trigger);
          continue;
        }

        DialogueLine line;
        line.speaker = item.value("speaker", "");
        line.text = item.at("text").get<std::string>();

        const auto portraitIt = item.find("portrait");
        if (portraitIt != item.end()) {
          if (!portraitIt->is_object()) {
            std::fprintf(stderr, "对白字段错误: %s: portrait 必须是对象\n",
                         path.c_str());
            return false;
          }

          const nlohmann::json &portrait = *portraitIt;
          line.portrait.sprite = portrait.value("sprite", line.speaker);
          line.portrait.animation =
              portrait.value("animation", "normal");
          const std::string side = portrait.value("side", "left");
          line.portrait.side =
              side == "right" ? PortraitSide::Right : PortraitSide::Left;
          line.portrait.flip = portrait.value("flip", false);
          line.portrait.upsideDown =
              portrait.value("upsideDown", false);
          line.portrait.pop = portrait.value("pop", false);
        }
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
