#pragma once

#include "engine/asset/asset.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace celeste::game {

enum class DialogueAnchor { Top, Middle, Bottom };

struct DialogueLine {
  std::string speaker;
  std::string text;
};

struct DialogueTrigger {
  int index = 0;
  bool silent = false;
};

using DialogueEntry = std::variant<DialogueLine, DialogueTrigger>;

struct DialogueScript {
  DialogueAnchor anchor = DialogueAnchor::Top;
  std::vector<DialogueEntry> entries;
};

class DialogueAsset : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "dialogue";

  void set(std::unordered_map<std::string, DialogueScript> dialogues) {
    this->dialogues = std::move(dialogues);
  }

  const DialogueScript *get(const std::string &key) const {
    const auto it = this->dialogues.find(key);
    if (it == this->dialogues.end())
      return nullptr;

    return &it->second;
  }

private:
  std::unordered_map<std::string, DialogueScript> dialogues;
};

} // namespace celeste::game
