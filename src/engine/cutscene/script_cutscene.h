#pragma once

#include "engine/cutscene/cutscene.h"
#include "engine/script/commands.h"
#include "engine/script/script_asset.h"
#include "engine/script/script_runner.h"

#include <utility>

namespace celeste::cutscene {

class ScriptCutscene : public Cutscene {
private:
  const script::ScriptAsset &asset;
  script::CommandRegistry commands;

public:
  ScriptCutscene(const script::ScriptAsset &asset,
                 script::CommandRegistry commands)
      : asset(asset), commands(std::move(commands)) {}

  script::Task run() override {
    co_await script::run(this->asset, this->commands);
  }
};

} // namespace celeste::cutscene
