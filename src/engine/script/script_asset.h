#pragma once

#include "engine/asset/asset.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace celeste::script {

using Value = std::variant<bool, float, std::string>;
using Args = std::unordered_map<std::string, Value>;

struct Step {
  std::string command;
  Args args;
};

class ScriptAsset : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "script";

  void setSteps(std::vector<Step> steps) { this->steps = std::move(steps); }

  const std::vector<Step> &getSteps() const { return this->steps; }

private:
  std::vector<Step> steps;
};

} // namespace celeste::script
