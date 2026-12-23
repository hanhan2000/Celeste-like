#pragma once

#include "engine/input/input_router.h"
#include "engine/script/script.h"
#include "engine/script/task_runner.h"

#include <memory>
#include <optional>

namespace celeste::game {

// 游戏内的过场会话运行器：同一时刻只允许一个过场
class CutsceneRunner {
private:
  struct Active {
    std::unique_ptr<script::Script> script;
    script::TaskHandle task;
    std::optional<input::InputRouter::Barrier> inputBarrier;
  };

  input::InputRouter &inputRouter;
  script::TaskRunner &taskRunner;
  std::unique_ptr<Active> active;
  bool skipRequested = false;

  void finish(bool skipped);

public:
  CutsceneRunner(input::InputRouter &inputRouter,
                 script::TaskRunner &taskRunner);
  ~CutsceneRunner();

  CutsceneRunner(const CutsceneRunner &) = delete;
  CutsceneRunner &operator=(const CutsceneRunner &) = delete;

  bool play(std::unique_ptr<script::Script> script);
  void skip();
  void update();

  bool isPlaying() const { return this->active != nullptr; }
};

} // namespace celeste::game
