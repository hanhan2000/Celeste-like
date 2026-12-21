#pragma once

#include "engine/script/script_asset.h"
#include "engine/script/task.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::script {

using Command = std::function<Task(const Args &)>;

class CommandRegistry {
private:
  std::unordered_map<std::string, Command> commands;

public:
  void add(std::string name, Command command) {
    this->commands.insert_or_assign(std::move(name), std::move(command));
  }

  const Command *find(const std::string &name) const {
    const auto it = this->commands.find(name);
    if (it == this->commands.end())
      return nullptr;
    return &it->second;
  }
};

} // namespace celeste::script
