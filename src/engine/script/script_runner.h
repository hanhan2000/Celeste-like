#pragma once

#include "engine/script/commands.h"
#include "engine/script/script_asset.h"
#include "engine/script/task.h"

#include <cstdio>

namespace celeste::script {

// 顺序执行脚本步骤；未知命令报错并结束脚本
inline Task run(const ScriptAsset &script, const CommandRegistry &commands) {
  for (const Step &step : script.getSteps()) {
    const Command *command = commands.find(step.command);
    if (command == nullptr) {
      std::fprintf(stderr, "未知脚本命令: %s\n", step.command.c_str());
      co_return;
    }

    co_await (*command)(step.args);
  }
}

} // namespace celeste::script
