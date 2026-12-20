#pragma once

#include "engine/asset/asset.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::game {

struct DialogueLine {
  std::string speaker;
  std::string text;
};

class DialogueAsset : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "dialogue";

  void set(std::unordered_map<std::string, std::vector<DialogueLine>> dialogues) {
    this->dialogues = std::move(dialogues);
  }

  const std::vector<DialogueLine> *get(const std::string &key) const {
    const auto it = this->dialogues.find(key);
    if (it == this->dialogues.end())
      return nullptr;
    return &it->second;
  }

private:
  std::unordered_map<std::string, std::vector<DialogueLine>> dialogues;
};

} // namespace celeste::game
